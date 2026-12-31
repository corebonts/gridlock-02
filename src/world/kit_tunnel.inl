// ============================================================================
//  PALISADE UNDER-RIVER TUNNEL, MAINTENANCE COMPLEX & UNDERGROUND SKATE PARK
//  Included inside gridlock_kit_impl::Kit (world_kit.cpp).
//  Do NOT add non-static data members to Kit; atlas UVs must be inline static.
// ============================================================================

inline static vec4 tTunStateNY, tTunStateNJ, tTunSpeed, tTunMaint, tTunCaisson, tTunNjPortal, tTunExitNJ, tTunWarn;

void paintTunnel();

// Helper: emit a warm subterranean tunnel light (always active 24/7 on TK_TUNNEL tiles).
void tunLight(vec3 p, float radius = 22.f, vec3 col = {1.55f, 1.12f, 0.62f}) {
  lights.push_back({p, col, radius, {0, 0, 0}, 0});
}

void tunWall(vec3 lo, vec3 hi, Finish f, int surf, bool fine, int skip = 0);

// Helper: central divider structural piers aligned to an exact 8 m grid from TUN_PORTAL_W (-1212).
// Each pier is 16 m solid concrete separated by a LONG 40 m open divider span with a low curb + destructible barriers!
static inline bool tunDivPier(int k) {
  if (k < 3 || k >= 100) return true;          // 24m/28m solid portal throat walls at both ends
  return (((k + 2) % 7) + 7) % 7 < 2;          // 2 solid segments (16m) + 5 open segments (40m)!
}

// Helper: maintenance bay entrance cutout on the north bore outer wall (exact 8 m grid segments k = 51..53 => x = -804..-780).
static inline bool tunMaintSeg(int k) { return k >= 51 && k <= 53; }

void tunnelSlice(float x0, float x1, bool fine);

void tunnelNear(float x0, float x1) { tunnelSlice(x0, x1, true); }
void tunnelFar(float x0, float x1) { tunnelSlice(x0, x1, false); }

// ============================================================================
//  MAINTENANCE BAY 4, DEWATERING PUMP ROOM, SERVICE TUNNEL & "THE CAISSON"
//  UNDERGROUND DIY SKATE PARK (beneath the Hudson River, north of North Bore)
// ============================================================================
void tunnelSkateBuild(bool fine);

void tunnelSkateNear() { tunnelSkateBuild(true); }
void tunnelSkateFar() { tunnelSkateBuild(false); }
