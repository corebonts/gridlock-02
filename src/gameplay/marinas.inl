// Streams 100% live, playable small watercraft at:
// - Manhattan Hudson Boat Basin (floating dock between Pier 44 & 45, z = 148..154)
// - NJ Palisade Marina (3 floating docks, z = -449, -399, -349)
// - Central Park Pond Boat Hire Jetty (POND_Y = -0.35 m)
// Uses Vehicle::stand >= 100 so stand IDs never collide with AirTraffic (0..7).

struct WaterTraffic {
  struct Mooring {
    int kind;
    vec3 p;
    float yaw;
  };
  struct Cruiser {
    int kind;
    float x, z0, speed;
  };
  static constexpr int STAND_BASE = 100;
  static constexpr int RIVER_BASE = 200;

  void step() {
    static const Mooring MOORINGS[] = {
        // ---- Manhattan NYC Marina (Hudson Boat Basin floating dock, x = -562..-484, z = 148..154, dockY = -1.25 m) ----
        // North slips (z < 148, bow facing north -PI/2 into open basin)
        {VK_JETSKI, {-494.f, WATER_Y, 148.f - .65f - 1.56f}, -PI / 2},
        {VK_RUNABOUT, {-510.f, WATER_Y, 148.f - .65f - 2.70f}, -PI / 2},
        {VK_SKIFF, {-528.f, WATER_Y, 148.f - .65f - 2.80f}, -PI / 2},
        {VK_SAILBOAT, {-548.f, WATER_Y, 148.f - .65f - 3.40f}, -PI / 2},
        // South slips (z > 154, bow facing south +PI/2 toward Pier 44 cove)
        {VK_JETSKI, {-498.f, WATER_Y, 154.f + .65f + 1.56f}, PI / 2},
        {VK_RUNABOUT, {-516.f, WATER_Y, 154.f + .65f + 2.70f}, PI / 2},
        {VK_SKIFF, {-534.f, WATER_Y, 154.f + .65f + 2.80f}, PI / 2},
        {VK_SAILBOAT, {-552.f, WATER_Y, 154.f + .65f + 3.40f}, PI / 2},

        // ---- NJ Palisade Marina (3 floating docks at z = -449, -399, -349, dockY = -1.25 m) ----
        // Every single boat at the marina is live and boardable.
        // Dock 0 (z = -449)
        {VK_JETSKI, {-1256.f, WATER_Y, -449.f - 3.6f - 1.56f}, -PI / 2},
        {VK_RUNABOUT, {-1240.f, WATER_Y, -449.f - 3.6f - 2.70f}, -PI / 2},
        {VK_SKIFF, {-1222.f, WATER_Y, -449.f - 3.6f - 2.80f}, -PI / 2},
        {VK_JETSKI, {-1256.f, WATER_Y, -449.f + 3.6f + 1.56f}, PI / 2},
        {VK_RUNABOUT, {-1236.f, WATER_Y, -449.f + 3.6f + 2.70f}, PI / 2},
        {VK_SAILBOAT, {-1212.f, WATER_Y, -449.f + 3.6f + 3.40f}, PI / 2},
        // Dock 1 (z = -399)
        {VK_JETSKI, {-1252.f, WATER_Y, -399.f - 3.6f - 1.56f}, -PI / 2},
        {VK_SKIFF, {-1234.f, WATER_Y, -399.f - 3.6f - 2.80f}, -PI / 2},
        {VK_SAILBOAT, {-1210.f, WATER_Y, -399.f - 3.6f - 3.40f}, -PI / 2},
        {VK_RUNABOUT, {-1248.f, WATER_Y, -399.f + 3.6f + 2.70f}, PI / 2},
        {VK_SKIFF, {-1228.f, WATER_Y, -399.f + 3.6f + 2.80f}, PI / 2},
        {VK_JETSKI, {-1204.f, WATER_Y, -399.f + 3.6f + 1.56f}, PI / 2},
        // Dock 2 (z = -349)
        {VK_JETSKI, {-1254.f, WATER_Y, -349.f - 3.6f - 1.56f}, -PI / 2},
        {VK_RUNABOUT, {-1234.f, WATER_Y, -349.f - 3.6f - 2.70f}, -PI / 2},
        {VK_SAILBOAT, {-1210.f, WATER_Y, -349.f - 3.6f - 3.40f}, -PI / 2},
        {VK_SKIFF, {-1244.f, WATER_Y, -349.f + 3.6f + 2.80f}, PI / 2},
        {VK_RUNABOUT, {-1220.f, WATER_Y, -349.f + 3.6f + 2.70f}, PI / 2},

        // ---- Northern NJ Hudson Cove Boat Launch (z = -1322.5, dock x = -1270..-1236) ----
        {VK_SKIFF, {-1248.f, WATER_Y, -1325.f - .65f - 2.80f}, -PI / 2},
        {VK_JETSKI, {-1256.f, WATER_Y, -1320.f + .65f + 1.56f}, PI / 2},

        // ---- Central Park Pond Boat Hire Jetty (POND_Y = -0.35 m) ----
        {VK_ROWBOAT, {623.8f, POND_Y, -1016.0f}, 0.10f},
        {VK_ROWBOAT, {623.8f, POND_Y, -1010.8f}, 0.25f},
        {VK_ROWBOAT, {623.8f, POND_Y, -1005.6f}, 0.05f},
        {VK_ROWBOAT, {617.0f, POND_Y, -1016.8f}, PI + .25f},
        {VK_ROWBOAT, {617.0f, POND_Y, -1006.2f}, PI - .20f},
        // Anglers Landing, beside the low finger of the fishing deck
        {VK_SKIFF, {1097, WATER_Y, -2285}, 0},
        {VK_JETSKI, {1097, WATER_Y, -2275}, 0},
    };
    static constexpr int N = (int)(sizeof(MOORINGS) / sizeof(MOORINGS[0]));
    bool used[N] = {};
    for (auto& c : cars.v) {
      if (!c.on || c.stand < STAND_BASE || c.stand >= STAND_BASE + N) continue;
      const int j = c.stand - STAND_BASE;
      if (c.driver < 0 && len(flat(c.p - hero.p)) > 270.f)
        cars.remove(c.id);
      else
        used[j] = true;
    }
    for (int j = 0; j < N; j++) {
      if (used[j]) continue;
      const Mooring& m = MOORINGS[j];
      if (len(flat(m.p - hero.p)) > 210.f) continue;
      int id = cars.spawn(m.kind, m.p, m.yaw, VM_SIM);
      if (id >= 0) {
        cars.v[id].stand = STAND_BASE + j;
        cars.v[id].engine = false;
      }
    }

    // ---- Hudson River NPC small watercraft (live, collidable, wave-riding, boardable) ----
    static const Cruiser CRUISERS[] = {
        {VK_SAILBOAT, -920.f, -200.f, 2.2f},
        {VK_RUNABOUT, -1060.f, 120.f, -7.2f},
        {VK_SKIFF, -850.f, 560.f, -5.4f},
        {VK_JETSKI, -1120.f, -420.f, 9.5f},
        {VK_RUNABOUT, -810.f, -700.f, 6.8f},
    };
    static constexpr int CN = (int)(sizeof(CRUISERS) / sizeof(CRUISERS[0]));
    bool cUsed[CN] = {};
    for (auto& c : cars.v) {
      if (!c.on || c.stand < RIVER_BASE || c.stand >= RIVER_BASE + CN) continue;
      const int j = c.stand - RIVER_BASE;
      const Cruiser& cr = CRUISERS[j];
      if (c.driver != DR_PLAYER && len(flat(c.p - hero.p)) > 420.f) {
        cars.remove(c.id);
        continue;
      }
      cUsed[j] = true;
      if (c.driver == DR_CIVIL) {
        const float dir = cr.speed >= 0.f ? 1.f : -1.f;
        const float targetSp = fabsf(cr.speed);
        const float wantYaw = atan2f(dir * 35.f, clampf(cr.x - c.p.x, -20.f, 20.f));
        c.in.steer = clampf(wrapPi(wantYaw - c.yaw()) * 1.8f, -1.f, 1.f);
        const float fwdSp = dot(flat(c.v), yawDir(c.yaw()));
        c.in.thr = clampf((targetSp - fwdSp) * .35f + .45f, 0.f, 1.f);
        c.in.brk = 0.f;
        c.in.hand = false;
        if (c.p.z > 1900.f) c.p.z -= 3800.f;
        if (c.p.z < -1900.f) c.p.z += 3800.f;
      }
    }
    for (int j = 0; j < CN; j++) {
      if (cUsed[j]) continue;
      const Cruiser& cr = CRUISERS[j];
      const float z = fmodf(cr.z0 + cr.speed * gTime + 1900.f + 38000.f, 3800.f) - 1900.f;
      const vec3 p{cr.x, WATER_Y, z};
      if (len(flat(p - hero.p)) > 360.f) continue;
      const float yaw = cr.speed >= 0.f ? PI / 2 : -PI / 2;
      int id = cars.spawn(cr.kind, p, yaw, VM_SIM);
      if (id >= 0) {
        cars.v[id].stand = RIVER_BASE + j;
        cars.v[id].driver = DR_CIVIL;
        cars.v[id].engine = true;
        cars.v[id].v = {0.f, 0.f, cr.speed};
      }
    }
  }
};
static WaterTraffic marinas;
