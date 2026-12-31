// ============================================================================
//  21. CITY PLAN
//      One drawing of the whole city as soft-edged polygons, built once from
//      gMap, turned and scaled on the GPU. The radar is a round window onto it,
//      the big map the same drawing with names, a legend and a pin.
// ============================================================================

static const char *VS_PLAN = R"GLSL(
layout(location=0) in vec2 aP; layout(location=1) in vec2 aN; layout(location=2) in vec3 aW; layout(location=3) in vec4 aC; uniform vec2 uX,uY,uO,uScr; uniform float uPpm; out vec4 vC;
void main(){ vec2 q=aP+aN*(max(aW.x,aW.y/uPpm)+(aW.z-.5)/uPpm),s=vec2(dot(uX,q),dot(uY,q))+uO; vC=vec4(aC.rgb,aC.a*(1.-aW.z)); gl_Position=vec4(s.x/uScr.x*2.-1.,1.-s.y/uScr.y*2.,0.,1.); }
)GLSL";
static const char *FS_PLAN = R"GLSL(
in vec4 vC; out vec4 o; uniform vec3 uRound; void main(){ o=vC; if(uRound.z>0.) o.a*=clamp(uRound.z-distance(gl_FragCoord.xy,uRound.xy)+.5,0.,1.); }
)GLSL";

struct Chart {
  struct V {
    float x, z, nx, nz, w, least, out;
    uint8_t c[4];
  };  // the corner moves along n by w metres, by `least` pixels at the least, and half a pixel in or out for the soft edge
  static constexpr unsigned WATER = 0x16384a, ROAD = 0x9b958d, WALK = 0x4b4850, LAND = 0x46444b, GREEN = 0x3c6334, SAND = 0x7d6c4a, WAY = 0xfbb51c,
                            HOT = 0xd9b98a;
  std::vector<V> vb;
  GLuint vao = 0, vbo = 0, rao = 0, rbo = 0;
  GLsizei n = 0, rn = 0;
  Prog prog;
  struct Part {
    vec2 c;
    float r;
    GLint first;
    GLsizei n;
  };
  std::vector<Part> part;
  std::vector<GLint> from;
  std::vector<GLsizei> many;
  struct Mark {
    const char *name;
    vec2 p;
    int tier;
  };
  std::vector<Mark> marks;
  std::vector<Blip> fixed;  // names on the big map; places that are always on it

  // ---- drawing it ----
  void put(vec2 p, vec2 q, float w, float least, float out, vec4 c) {
    V v{p.x, p.y, q.x, q.y, w, least, out, {Ink::b8(c.x), Ink::b8(c.y), Ink::b8(c.z), Ink::b8(c.w)}};
    vb.push_back(v);
  }
  void fill(const Poly &q, vec4 c) {
    const size_t N = q.size();
    if (N < 3) return;
    float s = polyArea(q) > 0 ? 1.f : -1.f;
    std::vector<vec2> u(N);
    vec2 m{0, 0};
    for (size_t i = 0; i < N; i++) {
      m = m + q[i] * (1.f / N);
      vec2 a = norm(q[i] - q[(i + N - 1) % N]), b = norm(q[(i + 1) % N] - q[i]), k = norm(vec2{a.y + b.y, -a.x - b.x} * s);
      u[i] = k * (1 / std::max(.4f, dot(k, vec2{b.y, -b.x} * s)));
    }
    for (size_t i = 0; i < N; i++) {
      size_t j = (i + 1) % N;
      put(m, {0, 0}, 0, 0, 0, c);
      put(q[i], u[i], 0, 0, 0, c);
      put(q[j], u[j], 0, 0, 0, c);
      for (int k : {0, 1, 2, 0, 2, 3}) {
        bool a = k == 0 || k == 3;
        put(q[a ? i : j], u[a ? i : j], 0, 0, k > 1 ? 1.f : 0.f, c);
      }
    }
  }
  void rect(float x0, float z0, float x1, float z1, vec4 c) { fill({{x0, z0}, {x1, z0}, {x1, z1}, {x0, z1}}, c); }
  void disc(float x, float z, float r, vec4 c, float ry = -1) {
    Poly q;
    for (int i = 0; i < 28; i++) q.push_back({x + r * cosf(TAU * i / 28), z + (ry > 0 ? ry : r) * sinf(TAU * i / 28)});
    fill(q, c);
  }
  void band(const std::vector<vec2> &p, float hw, float least, vec4 c) {
    const size_t N = p.size();
    if (N < 2) return;
    std::vector<vec2> u(N);
    for (size_t i = 0; i < N; i++) {
      vec2 a = norm(p[std::max<size_t>(i, 1)] - p[std::max<size_t>(i, 1) - 1]), b = norm(p[std::min(i + 1, N - 1)] - p[std::min(i + 1, N - 1) - 1]),
           k = norm(vec2{-a.y - b.y, a.x + b.x});
      u[i] = k * (1 / std::max(.5f, dot(k, vec2{-b.y, b.x})));
    }
    for (size_t i = 0; i + 1 < N; i++) {
      vec2 a = p[i], b = p[i + 1], ua = u[i], ub = u[i + 1];
      put(a, ua, hw, least, 0, c);
      put(b, ub, hw, least, 0, c);
      put(b, ub * -1.f, hw, least, 0, c);
      put(a, ua, hw, least, 0, c);
      put(b, ub * -1.f, hw, least, 0, c);
      put(a, ua * -1.f, hw, least, 0, c);
      for (float s : {1.f, -1.f})
        for (int k : {0, 1, 2, 0, 2, 3}) {
          bool e = k == 0 || k == 3;
          put(e ? a : b, (e ? ua : ub) * s, hw, least, k > 1 ? 1.f : 0.f, c);
        }
    }
  }
  void dashedBand(const std::vector<vec2> &p, float dashLen, float gapLen, float hw, float least, vec4 c) {
    if (p.size() < 2) return;
    float total = 0;
    for (size_t i = 0; i + 1 < p.size(); i++) total += len(p[i + 1] - p[i]);
    if (total <= dashLen * 1.15f) {
      band(p, hw, least, c);
      return;
    }
    const float cycle = dashLen + gapLen;
    float acc = 0;
    std::vector<vec2> cur;
    for (size_t i = 0; i + 1 < p.size(); i++) {
      vec2 a = p[i], b = p[i + 1];
      float seg = len(b - a);
      if (seg < 1e-3f) continue;
      float s = 0;
      while (s < seg) {
        float phase = fmodf(acc + s, cycle);
        bool on = phase < dashLen;
        float step = std::min(seg - s, on ? (dashLen - phase) : (cycle - phase));
        vec2 p0 = a + (b - a) * (s / seg), p1 = a + (b - a) * ((s + step) / seg);
        if (on) {
          if (cur.empty() || len(cur.back() - p0) > .25f) cur.push_back(p0);
          cur.push_back(p1);
        } else if (cur.size() >= 2) {
          band(cur, hw, least, c);
          cur.clear();
        } else {
          cur.clear();
        }
        s += step;
      }
      acc += seg;
    }
    if (cur.size() >= 2) band(cur, hw, least, c);
  }
  static std::vector<vec2> flatten(const std::vector<vec3> &p, float ext = 0) {
    std::vector<vec2> o;
    for (vec3 v : p)
      if (o.empty() || len(vec2{v.x, v.z} - o.back()) > .5f) o.push_back({v.x, v.z});
    if (ext > 0 && o.size() > 1) {
      o.front() = o.front() - norm(o[1] - o[0]) * ext;
      size_t k = o.size() - 1;
      o[k] = o[k] + norm(o[k] - o[k - 1]) * ext;
    }
    return o;
  }

  void build() {
    auto C = [](unsigned h, float a = 1) { return Ink::C(h, a); };
    const float FAR = 4200;
    const vec4 road = C(ROAD), walk = C(WALK);
    // the land, with curved riverbanks, streets in it and blocks laid on top
    for (float z = -FAR; z < FAR; z += 40.f) {
      float zn = std::min(FAR, z + 40.f);
      fill({{queensShoreX(z), z}, {FAR, z}, {FAR, zn}, {queensShoreX(zn), zn}}, C(0x3f3d44));
    }
    for (float z = stZ(ST_TIP); z < stZ(ST_POINT);) {
      float zn = std::min(stZ(ST_POINT), z + 9.5f);
      Poly bank{{westShoreX(z), z}, {eastShoreX(z), z}, {eastShoreX(zn), zn}, {westShoreX(zn), zn}};
      if (z == stZ(ST_TIP)) bank.erase(bank.begin());
      if (zn == stZ(ST_POINT)) bank.pop_back();
      fill(bank, z < stZ(ST_FULL) || z >= stZ(ST_SOUTH) ? C(GREEN) : C(0x5b5860));
      z = zn;
    }
    for (int n = ST_LO; n <= ST_HI; ++n) {
      if (n > ST_SOUTH && n < ST_FULL) continue;
      int a = streetInset(n), b = AV_N-1-a;
      rect(avX(a)-avHW(a), stZ(n)-stHW(n), avX(b)+avHW(b), stZ(n)+stHW(n), road);
      if (n < ST_HI && n != ST_SOUTH) {
        a = blockInset(n);
        b = AV_N-1-a;
        rect(avX(a)-avHW(a), stZ(n+1), avX(b)+avHW(b), stZ(n), road);
      }
    }
    disc(SOUTH_X,2056,18,walk);
    rect(706, 1848, 750, 1880, C(0xd0a49a));  // Battery Banks Skatepark
    for (auto &w : coastalWays()) band(w.p, w.w*.5f, .8f, w.road ? road : C(0xab956a));
    disc(TIP_X,-2300,6,C(0xe4d6ad));
    rect(1072,-2283,1101,-2277,C(0x997851));
    rect(500,-2126,520,-2114,walk);
    // Roosevelt Island in the East River
    for (float z = -1560.f; z < -95.f; z += 24.f) {
      float zn = std::min(-95.f, z + 24.f);
      float ca = rooseveltCX(z), ha = rooseveltHW(z), cb = rooseveltCX(zn), hb = rooseveltHW(zn);
      if (ha > 1.f || hb > 1.f) fill({{ca - ha, z}, {ca + ha, z}, {cb + hb, zn}, {cb - hb, zn}}, C(GREEN));
    }
    // Northern Hudson basalt shoal islet
    disc(SHOAL_X, SHOAL_Z, SHOAL_RX, C(0x5d624d), SHOAL_RZ);
    for (float z = stZ(ST_FULL) - 6; z < stZ(ST_SOUTH) + 6; z += 24.f) {
      float zn = std::min(stZ(ST_SOUTH) + 6, z + 24.f);
      fill({{westShoreX(z), z}, {eastShoreX(z), z}, {eastShoreX(zn), zn}, {westShoreX(zn), zn}}, road);
      fill({{westShoreX(z), z}, {avX(A12) - 13, z}, {avX(A12) - 13, zn}, {westShoreX(zn), zn}}, walk);
    }
    rect(avX(A1) + 8, stZ(ST_FULL) - 6, EDR_X - EDR_HW, stZ(ST_SOUTH) + 6, C(0x44424a));
    for (int k : {65, 59, 42, 34}) rect(avX(A1), stZ(k) - 9, EDR_X, stZ(k) + 9, road);
    rect(PARK_X0, PARK_Z0, PARK_X1, PARK_Z1, C(GREEN));
    disc(POND.x, POND.y, POND_R, C(WATER));
    {
      static const vec2 lawn[] = {{360, -1000}, {470, -1120}, {600, -1230}, {390, -1260}, {700, -1150}};
      for (vec2 q : lawn) disc(q.x, q.y, 34, C(0x4c7a40), 24);
      std::vector<vec2> w;
      for (int i = 0; i <= 40; i++) {
        float t = i / 40.f;
        w.push_back({lerp(300, 760, t), -950 - 90 * sinf(t * PI * 1.6f) - 60 * t});
      }
      band(w, 2.2f, .8f, C(0x8a8a68));
      w.clear();
      for (int i = 0; i <= 40; i++) {
        float t = i / 40.f;
        w.push_back({420 + 60 * sinf(t * 5), lerp(-935, -1420, t)});
      }
      band(w, 2.2f, .8f, C(0x8a8a68));
      w.clear();
      for (int i = 0; i <= 40; i++) {
        float t = i / 40.f;
        w.push_back({lerp(770, 300, t), -1180 - 60 * sinf(t * 6)});
      }
      band(w, 5, .9f, C(0x9a9484));
    }
    cut({0, 0}, 1e9f);
    // blocks and what stands on them
    std::vector<std::vector<Kit::Lot>> lots(gMap.block.size());
    World::parallel((int)gMap.block.size(), [&](int i) { lots[i] = Kit::plan(gMap.block[i]); });
    for (size_t i = 0; i < gMap.block.size(); i++) {
      const Block &b = gMap.block[i];
      if (b.special == BK_PARK) continue;
      if (b.special != BK_BRYANT)
        for (auto &p : b.pad) fill(p, walk);
      for (auto &l : lots[i]) {
        float k = sat(l.H / 150);
        fill(insetPoly(l.p, [](vec2) { return .5f; }), Ink::lit(C(0x2a2930), 1 + .75f * k));
      }
      if (b.special != BK_CITY && b.special != BK_SKATE) special(b);
      cut({(b.x0 + b.x1) * .5f, (b.z0 + b.z1) * .5f}, 120);
    }
    rect(-80, stZ(47) - 6, 80, stZ(47) + 6, C(0x6d6455));  // the skate block has no traffic
    for (int i = 1; i < 4; i++) {
      vec4 c = C(0x2b5a70, .75f - i * .17f);
      float o = 9.f * i;
      std::vector<vec2> bw, be, bq, bn;
      for (float z = -FAR; z <= FAR;) {
        if (z > stZ(ST_TIP) && z < stZ(ST_POINT)) {
          bw.push_back({westShoreX(z) - o, z});
          be.push_back({eastShoreX(z) + o, z});
        }
        bq.push_back({queensShoreX(z) - o, z});
        float nx = (z > YARD_Z0 - o && z < YARD_Z1 + o) ? YARD_X
                   : (z > OIL_Z0 - o && z < OIL_Z1 + o) ? OIL_X
                   : (z > TUN_NJ_Z0 - o && z < TUN_NJ_Z1 + o) ? TUN_NJ_X1
                                                        : njShoreX(z);
        bn.push_back({nx + o, z});
        z += ((z >= stZ(ST_TIP) - 20.f && z < stZ(ST_FULL)) || (z >= stZ(ST_SOUTH) && z < stZ(ST_POINT))) ? 12.f : 45.f;
      }
      bw.push_back({SOUTH_X, stZ(ST_POINT) + o});
      std::reverse(bw.begin(), bw.end());
      bw.push_back({TIP_X, stZ(ST_TIP) - o});
      bw.insert(bw.end(), be.begin(), be.end());
      bw.push_back(bw.front());
      band(bw, .7f, .5f, c);
      band(bq, .7f, .5f, c);
      band(bn, .7f, .5f, c);
    }  // lines in the water along the curved banks
    // the shore: piers, the ship, the ferry docks (including 63rd St Riverside Pier)
    struct P {
      float x, z0, z1;
      int k;
    };
    static const P pier[] = {{-668, -1240, -1204, 0},
                             {-606, -902, -866, 1}, {-700, -676, -618, 1}, {-700, -314, -232, 1}, {-556, -140, -124, 0}, {-700, 2, 23, 0},
                             {-650, 168, 214, 2},   {-590, 262, 274, 0},   {-560, 320, 331, 0},   {-520, 414, 424, 0},   {-540, 466, 524, 1},
                             {-630, 618, 676, 0},   {-690, 772, 830, 2},   {-566, 926, 966, 0},   {-600, 1000, 1050, 1}};
    for (auto &p : pier) {
      float sx = westShoreX((p.z0 + p.z1) * .5f);
      rect(p.x, p.z0, sx + 2, p.z1, C(0x5a5650));
      if (p.k == 1) rect(p.x + 6, p.z0 + 5, sx - 14, p.z1 - 5, C(0x35333a));
      if (p.k == 2) rect(p.x + 8, p.z0 + 6, sx - 40, p.z1 - 6, C(GREEN));
    }
    // Manhattan Hudson Boat Basin floating dock (between Pier 44 & 45)
    rect(-562, 148, SHORE_W + 1, 154, C(0x8c7050));
    fill({{-488, 30}, {-618, 27}, {-690, 37}, {-702, 40}, {-702, 52}, {-690, 56}, {-638, 67}, {-512, 67}, {-488, 61}}, C(0x5c666e));
    for (vec2 h : {vec2{-502, 948}, vec2{-525, 948}, vec2{-548, 948}}) disc(h.x, h.y, 7, C(0x2c2b31));
    // New Jersey: the curved bank, the cliff, the town, the quarry
    for (float z = -FAR; z < FAR; z += 40.f) {
      float zn = std::min(FAR, z + 40.f);
      fill({{NJ_TOP - 10, z}, {njShoreX(z), z}, {njShoreX(zn), zn}, {NJ_TOP - 10, zn}}, C(0x4f5146));
    }
    // Northern NJ Hudson Cove boat launch dock
    rect(-1270, -1325, -1236, -1320, C(0x8c7050));
    rect(NJ_SHORE - 1, YARD_Z0, YARD_X, YARD_Z1, C(0x5a5650));
    rect(NJ_SHORE, 482, YARD_X - 30, 545, C(0x474349));
    rect(NJ_SHORE, 636, YARD_X - 60, 694, C(0x474349));
    fill({{-1147, 594}, {-1121, 594}, {-1121, 822}, {-1134, 846}, {-1147, 822}}, C(0x6b3a34));
    // South Port Oil Refinery Wharf, Tanker Jetty & Moored Coastal Tanker (Harbor Tug Basin z=700..770 stays open water)
    rect(NJ_SHORE - 1, OIL_Z0, OIL_X, OIL_Z1, C(0x5a5650));
    rect(NJ_SHORE - 1, TUN_NJ_Z0, TUN_NJ_X1, TUN_NJ_Z1, C(0x5a5650));  // Palisade Tunnel NJ Portal Quay
    rect(OIL_X - 1, 888, -1148, 912, C(0x66625c));
    fill({{-1174, 922}, {-1158, 922}, {-1158, 988}, {-1166, 996}, {-1174, 988}}, C(0x364452));
    for (float tx : {-1245.f, -1219.f}) {
      disc(tx, 814.f, 10.5f, C(0x747670));
      disc(tx, 918.f, 10.5f, C(0x747670));
      disc(tx, 946.f, 10.5f, C(0x747670));
    }
    for (vec4 j : {vec4{-1186, -452, -446, 0}, vec4{-1186, -402, -396, 0}, vec4{-1186, -352, -346, 0}}) rect(NJ_SHORE, j.y, j.x, j.z, C(0x5a5650));
    rect(-1290, -232, -1273, -98, C(0x35333a));
    rect(-1289, -694, -1273, -590, C(0x35333a));
    rect(-1290, 270, -1274, 400, C(0x35333a));
    rect(-1292, 466, -1274, 518, C(0x35333a));
    rect(-1288, 712, -1254, 756, C(0xd0a49a));  // Portside DIY Skate Plaza
    std::vector<vec2> edge;
    for (float z = NJ_TILE_NORTH; z <= 1500; z += 12) edge.push_back({brink(z), z});
    for (size_t i = 0; i + 1 < edge.size(); i++) fill({{-FAR, edge[i].y}, edge[i], edge[i + 1], {-FAR, edge[i + 1].y}}, C(LAND));
    rect(-FAR, -FAR, NJ_TOP, NJ_TILE_NORTH + 10, C(LAND));
    rect(-FAR, 1490, NJ_TOP, FAR, C(LAND));
    band(edge, 1.6f, 1.1f, C(0x8c7f6c));
    for (size_t i = 0; i < edge.size(); i++)
      band({edge[i], edge[i] + vec2{11.f + 4 * (i & 1), 0}}, .8f, .5f, C(0x8c7f6c, .8f));  // hachures down the cliff face
    for (int k = -1; k < 10; k++)
      for (int i = 0; i < 4; i++) {
        float x0 = i == 0 ? NJ_TOP - 6 : NJ_AV[i - 1] - 8, x1 = i < 3 ? NJ_AV[i] + 8 : NJ_OLD_EDGE, z0 = k < 0 ? -1240 : NJ_ST[k] + 8,
              z1 = k < 9 ? NJ_ST[k + 1] - 8 : 700;
        if (i == 0 && k == 9) continue;
        if (x0 - x1 < 10) continue;
        rect(x1, z0, x0, z1, C(0x38363d));
        if (i == 1 || i == 2) {
          float x = x1 + 7;
          Rng r(k * 5 + i);
          while (x < x0 - 18) {
            float w = r.r(12, 20);
            for (int s = 0; s < 2; s++) {
              float d = r.r(13, 22), z = s ? z1 - 5 - d : z0 + 5;
              rect(x, z, x + w, z + d, Ink::lit(C(0x2b2a30), r.r(1, 1.3f)));
            }
            x += w + r.r(3, 8);
          }
        }
      }
    rect(MAP_X0 + 12, -1390, AIRPORT_RD - 30, BR_Z - 48, C(GREEN));
    rect(AIRPORT_RD + 30, -1390, NJ_OLD_EDGE - 10, -1120, C(GREEN));
    rect(MAP_X0 + 12, BR_Z + 45, IND_WEST_X - 24, 1080, C(GREEN));
    rect(IND_WEST_X - 10, IND_ST_S + 28, NJ_OLD_EDGE - 10, 1080, C(GREEN));
    // Palisade Airpark Industrial District pads & major factory/warehouse footprints
    rect(AIRPORT_RD + 10, -1085, NJ_OLD_EDGE - 6, IND_ST_S - 10, C(0x424148));
    rect(IND_WEST_X + 10, IND_ST_M + 10, AIRPORT_RD - 10, IND_ST_S - 10, C(0x424148));
    rect(-1568, 488, -1430, 780, C(0x424148));
    for (vec4 fb : {vec4{-2081, -877, -2019, -843}, vec4{-2061, -618, -2007, -582}, vec4{-2080, -385, -2012, -355},
                    vec4{-2080, -245, -2012, -215}, vec4{-2086, -73, -2022, -39},   vec4{-2086, 46, -2022, 78},
                    vec4{-2083, 497, -2021, 533},   vec4{-2225, 188, -2183, 252},   vec4{-2327, 678, -2263, 712},
                    vec4{-1508, 522, -1464, 548}})
      rect(fb.x, fb.y, fb.z, fb.w, C(0x2b2a30));
    rect(-2116, -444, -2072, -402, C(0xd0a49a));  // Foundry Banks DIY Skatepark
    rect(PIT_X0, PIT_Z0, PIT_X1, PIT_Z1, C(0x6a5c42));
    rect(PIT_X0 + 18, PIT_Z0 + 18, PIT_X1 - 18, PIT_Z1 - 18, C(SAND));
    {
      std::vector<vec2> t;
      for (size_t i = 0; i < njCourse().p.size(); i += 6) t.push_back({njCourse().p[i].x, njCourse().p[i].z});
      t.push_back(t[0]);
      band(t, 3.4f, 1, C(0x4e4130));
    }
    rect(-1310, -1240, RIVER_RD + 8, -1000, C(0x4f5146));
    namespace cc = CasinoCity;
    rect(cc::X[0] - 75, NJ_TILE_NORTH + 35, NjLand::CX0, cc::Z[0] - 8, C(GREEN));
    rect(cc::X[4], cc::Z[cc::NZ], cc::X[cc::NX], NJ_ST_N[1], C(GREEN));
    for (int j = 0; j < cc::NZ; ++j)
      for (int i = 0; i < cc::NX; ++i) {
        auto b = cc::lot(i,j);
        const float u = b.cx(), v = b.cz(), w = (b.x1-b.x0)*.39f;
        rect(b.x0,b.z0,b.x1,b.z1,C(0x38363d));
        auto footprint = [&](float dx, float dz, float rx, float rz, unsigned col = 0x292831) {
          rect(u+dx-rx, v+dz-rz, u+dx+rx, v+dz+rz, C(col));
        };
        switch (b.use) {
          case cc::Garden:
            if (i == 3 && j == 2) {
              for (float x : {-58.f,58.f}) for (float z : {-28.f,28.f}) footprint(x,z,16,20,GREEN);
              footprint(0,0,34,26,0x645954);
            } else {
              for (float x : {-1.f,1.f}) for (float z : {-1.f,1.f}) footprint(x*w*.63f,z*28,w*.48f,20,GREEN);
            }
            break;
          case cc::Clock: disc(u,v,22,C(0x86745e)); disc(u,v,15,C(WATER)); break;
          case cc::Garage: footprint(0,0,47,28); break;
          case cc::Hotel: footprint(0,0,w,35); break;
          case cc::MotorInn: footprint(-14,-14,31,9); footprint(0,41,w,9); footprint(35,22,12,5); break;
          case cc::Shops:
            for (float x : {-1.f,1.f}) {
              footprint(x*w*.62f,0,w*.48f,21);
              for (float z : {-44.f,44.f}) footprint(x*w*.62f,z,w*.48f,8);
            }
            break;
          case cc::Arcade: for (float x : {-31.f,31.f}) footprint(x,0,24,34); break;
          case cc::Gateway: footprint(0,8,36,19); break;
          case cc::Theatre: footprint(0,0,53,36); break;
          default:
            footprint(0,b.use == cc::Imperial ? 5 : -5,65,38,0x594738);
            footprint(0,b.use == cc::Imperial ? -39 : 39,14,7,0x9b8054);
        }
      }
    // roads over it all, so that none is thinner than a line can be
    for (int pass = 0; pass < 2; pass++)
      for (auto &r : gMap.road) {
        bool high = r.kind == RK_BRIDGE || r.kind == RK_TUNNEL;
        if (high != (pass == 1)) continue;
        auto p = flatten(r.p, high ? 1.f : 4.f);
        float hw = r.kind == RK_JERSEY && r.hw > 12 ? 12.f : r.hw;
        if (r.kind == RK_BRIDGE) band(p, hw + 3, 2.4f, C(0x201e25));
        if (r.kind == RK_TUNNEL) band(p, hw + 2.5f, 2.0f, C(0x1b2830, .85f));
        if (r.kind == RK_JERSEY) band(p, hw + 1.8f, 1.1f, C(0x33313a));
      }
    for (int pass = 0; pass < 2; pass++)
      for (auto &r : gMap.road) {
        bool high = r.kind == RK_BRIDGE || r.kind == RK_TUNNEL;
        if (high != (pass == 1)) continue;
        float hw = r.kind == RK_JERSEY && r.hw > 12 ? 12.f : r.hw;
        band(flatten(r.p, high ? 1.f : 4.f), hw,
             r.kind == RK_AVENUE || r.kind == RK_BROADWAY ? 1.1f
             : high                                       ? 1.2f
                                                          : .7f,
             r.kind == RK_BROADWAY ? C(HOT)
             : r.kind == RK_BRIDGE ? C(0xc8bba2)
             : r.kind == RK_TUNNEL ? C(0x56848a, .85f)
                                   : road);
      }
    rect(MAP_X0, BR_Z - 8, IND_WEST_X, BR_Z + 8, road);
    rect(AIRPORT_RD - 22, -1312, AIRPORT_RD + 22, -1264, C(0x5a5860));
    for (int field = 0; field < 2; ++field) {
      auto p = AIRFIELD[field];
      rect(p.x - 42, p.z - 180, p.x + 42, p.z + 180, C(0x696970));
      if (field == 0) {
        rect(p.x + 42, p.z - 155, p.x + 78, p.z - 46, C(0x76767c));
        rect(p.x + 42, p.z + 10, p.x + 78, p.z + 155, C(0x76767c));
        rect(p.x + 42, p.z - 46, p.x + 50, p.z + 10, C(0x76767c));
        rect(p.x + 48, p.z - 109, p.x + 72, p.z - 75, C(0x965a44));
        rect(p.x + 49, p.z + 66, p.x + 71, p.z + 98, C(0x6a7882));
        rect(p.x + 49, p.z + 25, p.x + 67, p.z + 47, C(0x8e8678));
      } else {
        rect(p.x - 96, p.z - 165, p.x - 42, p.z + 165, C(0x76767c));
        rect(p.x - 78, p.z - 93, p.x - 54, p.z - 59, C(0x78827c));
        rect(p.x - 77, p.z + 52, p.x - 55, p.z + 84, C(0x6a7882));
        rect(p.x - 73, p.z - 23, p.x - 55, p.z - 1, C(0x8e8678));
      }
      rect(p.x - 1, p.z - 170, p.x + 1, p.z + 170, C(0xffffff));
      rect(p.x + 42, p.z - 6, field ? AIRPORT_RD : SHORE_W, p.z + 6, C(0xbab5a5));
      vec3 park = AIR_PARK[field];
      float w = field ? 10 : 23, h = field ? 30 : 18;
      rect(park.x - w, park.z - h, park.x + w, park.z + h, C(0xd0a49a));
    }
    for (float x : {BR_TOWER_E, BR_TOWER_W})
      for (float s : {-1.f, 1.f}) rect(x - 5, BR_Z + s * 15 - 4, x + 5, BR_Z + s * 15 + 4, C(0xb0563a));
  }
  // Outlines of the great buildings, each in a warmer tone than the rows around it.
  void special(const Block &b) {
    const vec4 c = Ink::C(0x5c4b37), hi = Ink::C(0x8f7043), g = Ink::C(GREEN);
    const float x0 = b.x0 + 6, x1 = b.x1 - 6, z0 = b.z0 + 6, z1 = b.z1 - 6, cx = (x0 + x1) * .5f, cz = (z0 + z1) * .5f;
    auto whole = [&](vec4 k) {
      for (auto &p : b.pad) fill(insetPoly(p, [](vec2) { return 6.f; }), k);
    };
    switch (b.special) {
      case BK_GARDEN:
        rect(cx + 34, z0, x1, z1, c);
        disc(cx - 14, cz, 34, hi, 25);
        break;
      case BK_BRYANT:
        if (b.n == 41) break;
        {
          float a = avX(b.i) + avHW(b.i), e = avX(b.i + 1) - avHW(b.i + 1), t = b.z0, u = b.z1;
          rect(a, t, e, u, Ink::C(WALK));
          rect(a + 7, t + 8, a + 84, u - 8, g);
          rect(a + 18, t + 22, a + 74, u - 22, Ink::C(0x4c7a40));
          rect(a + 96, t + 10, e - 8, u - 10, hi);
        }
        break;
      case BK_EMPIRE:
        whole(c);
        rect(cx - 8, cz - 16, cx + 46, cz + 16, hi);
        break;
      case BK_ROCK:
        whole(c);
        if (b.n == 49)
          rect(x0 + 8, cz - 11, cx + 8, cz + 11, hi);
        else
          rect(x0 + 6, z0 + 4, x0 + 40, z1 - 4, hi);
        rect(cx + 18, cz - 9, x1 - 8, cz + 9, Ink::C(WALK));
        break;
      case BK_PATRICK:
        rect(x0, cz - 13, x1 - 40, cz + 13, hi);
        rect(cx - 2, cz - 22, cx + 14, cz + 22, hi);
        break;
      case BK_CIRCLE:
        whole(c);
        break;
      case BK_JAVITS:
        rect(x0 + 4, z0 - 4, x1 - 4, z1 + 4, Ink::C(0x465a5c));
        rect(x0 + 30, z0 - 4, x1 - 30, z1 + 4, Ink::C(0x5a7376));
        break;
      case BK_CHRYSLER:
        whole(c);
        rect(x0 + 12, cz - 15, x0 + 42, cz + 15, hi);
        break;
      case BK_CENTRAL:
        whole(c);
        rect(x0 + 10, z0 + 4, x1 - 60, z1 - 4, hi);
        break;
      case BK_LEVER:
        rect(x0, z0 + 8, x0 + 60, z1 - 8, c);
        rect(cx + 20, z0, x1, z1, c);
        break;
      default:
        if (b.special > BK_EXT_START) {
          whole(c);
          rect(x0 + 8, z0 + 6, x1 - 8, z1 - 6, hi);
        } else {
          whole(c);
        }
    }
  }
  void cut(vec2 at, float r) {
    GLint a = part.empty() ? 0 : part.back().first + part.back().n;
    if ((GLint)vb.size() > a) part.push_back({at, r, a, (GLsizei)((GLint)vb.size() - a)});
  }  // closes a piece of the drawing that can be left out when it is far away
  void init() {
    prog = makeProg("plan", VS_PLAN, FS_PLAN, "", false, false);
    build();
    cut({0, 0}, 1e9f);
    n = (GLsizei)vb.size();
    auto arrays = [](GLuint &a, GLuint &b) {
      glGenVertexArrays(1, &a);
      glGenBuffers(1, &b);
      glBindVertexArray(a);
      glBindBuffer(GL_ARRAY_BUFFER, b);
      static const int k[] = {2, 2, 3};
      size_t o = 0;
      for (int i = 0; i < 3; i++) {
        glEnableVertexAttribArray(i);
        glVertexAttribPointer(i, k[i], GL_FLOAT, 0, sizeof(V), (void *)o);
        o += k[i] * 4;
      }
      glEnableVertexAttribArray(3);
      glVertexAttribPointer(3, 4, GL_UNSIGNED_BYTE, 1, sizeof(V), (void *)o);
    };
    arrays(vao, vbo);
    glBufferData(GL_ARRAY_BUFFER, vb.size() * sizeof(V), vb.data(), GL_STATIC_DRAW);
    arrays(rao, rbo);
    std::vector<V>().swap(vb);
    auto mid = [](int i, int k) { return vec2{avX(i) + AV_P * .5f, stZ(k) - ST_P * .5f}; };
    marks = {{"THE IMPERIAL", {-2017.5f,-1856}, 0}, {"GOLDEN CAVALIER", {-1832.5f,-1920}, 1},
             {"ROYAL MARINER", {-1650,-1920}, 1}, {"LUCKY SEVEN PLAZA", {-1832.5f,-1822.5f}, 1},
             {"HIGH ROLLER SKATEPARK", {-1832.5f,-1687.5f}, 1},
             {"CASINO ARCADE", {-1650,-1856}, 1}, {"STARLIGHT THEATRE", {-2210,-1920}, 1},
             {"VISITOR CENTER", {-1490,-1822.5f}, 1}, {"HUDSON VISTA", {-1401,-1687.5f}, 1}, {"OCEAN CITY", {-1262,-1162}, 1},
             {"BATTERY POINT", {SOUTH_X,2056}, 0}, {"BATTERY BANKS", {728, 1864}, 1}, {"NORTH POINT LIGHT", {TIP_X,-2300}, 0}, {"ANGLERS LANDING", {1089,-2280}, 1},
             {"NORTHWOOD LOOKOUT", {510,-2120}, 1}, {"TIMES SQUARE", {bwayX(150), 150}, 0}, {"CENTRAL PARK", {520, -1105}, 0},       {"GRAND TERMINAL", mid(APARK, 42), 0},
             {"EMPIRE TOWER", mid(A6, 33), 0},       {"THE GARDEN", mid(A8, 33), 0},          {"HUDSON BRIDGE", {-880, BR_Z - 34}, 0},
             {"PALISADE TUNNEL", {-880, TUN_Z - 30}, 0},
             {"MERIDIAN CENTER", mid(A6, 49), 0},    {"CONVENTION CENTER", {-352, 798}, 0},   {"BUS TERMINAL", {176, 456}, 0},
             {"USS VIGILANCE", {-600, 46}, 0},       {"THE SKATE BLOCK", {0, 0}, 0},          {"COLUMBUS CIRCLE", {264, -912}, 1},
             {"PUBLIC LIBRARY", {735, 456}, 1},      {"HERALD SQUARE", {bwayX(960), 960}, 1}, {"POST OFFICE", mid(A9, 33), 1},
             {"CROWN TOWER", mid(ALEX, 42), 1},      {"ST. PATRICK'S", mid(A5, 50), 1},       {"THE CONCERT HALL", mid(A7, 56), 1},
             {"MODERN ART", mid(A6, 53), 1},         {"GRAND PLAZA", mid(A6, 58), 1},         {"SHIP TERMINAL", {-596, -273}, 1},
             {"HELIPORT", {-522, 946}, 1},           {"GREEN PIER", {-566, 191}, 1},          {"NYC MARINA", {-522, 151}, 0},
             {"FERRIES", {-510, 495}, 1},            {"BOAT HIRE", {621, -1010}, 1},
             {"QUARRY MOTOCROSS", {-1696, 606}, 0},  {"EXPORT TERMINAL", {-1208, 585}, 0},    {"CLIFF ROAD", {-1352, 110}, 1},
             {"NJ MARINA", {-1222, -399}, 0},        {"COFFEE WORKS", {-1240, -165}, 1},      {"TANK FARM", {-1291, 830}, 1},
             {"HUDSON COVE", {-1264, -1315}, 1},     {"NORTH BLUFF", {-1392, -1285}, 1},      {"RIVERSIDE PIER", {-600, -1222}, 1},
             {"SLANT TOWER", mid(ALEX, 53), 1},      {"PARK GATEWAY", {avX(APARK), stZ(45) - ST_P * .5f}, 1}};
    for (int i = 0; i < EXT_LANDMARK_N; i++) {
      const ExtLandmarkDesc &d = EXT_LANDMARKS[i];
      if (d.mapLabel && d.mapLabel[0]) {
        const float cx = (avX(d.av) + avX(d.av + d.avSpan)) * .5f;
        const float cz = (stZ(d.st) + stZ(d.st + d.stSpan)) * .5f;
        marks.push_back({d.mapLabel, {cx, cz}, d.mapTier});
      }
    }
    for (int law = 0; law < 2; law++)
      for (int i = 0; i < Player::REFUGE_N; i++) {
        auto &r = Player::refuges(law)[i];
        fixed.push_back({r.p, law ? 0x3d7bffu : 0xf7f0deu, law ? BI_PRECINCT : BI_HOSPITAL, false, r.name});
      }
  }

  // ---- views ----
  struct Eye {
    vec2 at{0, 0};
    float k = 1, a = 0;
    vec2 mid{0, 0};
    vec2 to(vec2 w) const {
      vec2 d = (w - at) * k;
      float c = cosf(a), s = sinf(a);
      return {mid.x + d.x * c - d.y * s, mid.y + d.x * s + d.y * c};
    }
    vec2 back(vec2 q) const {
      vec2 d = (q - mid) * (1 / k);
      float c = cosf(a), s = sinf(a);
      return {at.x + d.x * c + d.y * s, at.y - d.x * s + d.y * c};
    }
  };                                        // world point `at` lands on `mid`, k canvas units to the metre, turned by a
  void render(const Eye &e, float round) {  // round > 0 cuts a circle of that radius out of it
    ink.flush();
    glBindFramebuffer(GL_FRAMEBUFFER, ink.fb);
    glViewport(0, 0, ink.pw, ink.ph);
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    float c = cosf(e.a) * e.k, s = sinf(e.a) * e.k, u = 1 / ink.px;
    prog.use();
    prog.v2("uX", c, -s);
    prog.v2("uY", s, c);
    prog.v2("uO", e.mid.x - c * e.at.x + s * e.at.y, e.mid.y - s * e.at.x - c * e.at.y);
    prog.v2("uScr", ink.W, ink.H);
    prog.f("uPpm", e.k * u);
    prog.v3("uRound", {e.mid.x * u, ink.ph - e.mid.y * u, round * u});
    if (round > 0) {
      glEnable(GL_SCISSOR_TEST);
      glScissor((int)((e.mid.x - round) * u) - 1, (int)(ink.ph - (e.mid.y + round) * u) - 1, (int)(2 * round * u) + 3, (int)(2 * round * u) + 3);
    }
    from.clear();
    many.clear();
    const float R_ = (round > 0 ? round : len(vec2{ink.W, ink.H}) * .5f) / e.k;
    const vec2 mid = e.back(round > 0 ? e.mid : vec2{ink.W * .5f, ink.H * .5f});
    for (auto &q : part)
      if (len(q.c - mid) < R_ + q.r) {
        if (!from.empty() && from.back() + many.back() == q.first)
          many.back() += q.n;
        else {
          from.push_back(q.first);
          many.push_back(q.n);
        }
      }
    glBindVertexArray(vao);
    glMultiDrawArrays(GL_TRIANGLES, from.data(), many.data(), (GLsizei)from.size());
    if (rn) {
      glBindVertexArray(rao);
      glDrawArrays(GL_TRIANGLES, 0, rn);
    }
    if (round > 0) glDisable(GL_SCISSOR_TEST);
    glDisable(GL_BLEND);
  }

  // ---- foot & skate navigation: bidirectional roads + pedestrian paths (parks, plazas, bridge walkways, arcades) ----
  struct FootNav {
    struct Edge {
      int a = 0, b = 0;
      float cost = 0, weight = 1.f;
      std::vector<vec3> pts;
      std::vector<float> cum;
    };
    struct Adj {
      int to = -1, edge = -1;
      float cost = 0;
    };
    struct Node {
      vec3 p;
      bool road = false;
      std::vector<Adj> out;
    };
    struct Hit {
      int eid = -1;
      float s = 0, score = 1e18f;
      vec3 pt;
    };
    std::vector<Node> node;
    std::vector<Edge> edge;
    static constexpr float CELL = 40.f;
    static const int CX = 100 + NJ_EXTENSION / 40, CZ = 66 + (NORTH_EXTENSION + SOUTH_EXTENSION) / 40;
    std::vector<std::vector<int>> cell;
    std::once_flag built;

    static int cellOf(float x, float z) {
      int a = std::max(0, std::min(CX - 1, (int)floorf((x - MAP_X0) / CELL)));
      int b = std::max(0, std::min(CZ - 1, (int)floorf((z - MAP_Z0) / CELL)));
      return b * CX + a;
    }
    void addEdge(int a, int b, std::vector<vec3> pts, float weight) {
      if (a == b || a < 0 || b < 0) return;
      std::vector<vec3> clean;
      clean.reserve(pts.size() + 2);
      auto push = [&](vec3 q) {
        if (clean.empty() || len(clean.back() - q) > 0.05f) clean.push_back(q);
      };
      push(node[a].p);
      for (vec3 q : pts) push(q);
      if (len(clean.back() - node[b].p) > 0.05f)
        clean.push_back(node[b].p);
      else
        clean.back() = node[b].p;
      if (clean.size() < 2) return;
      std::vector<float> cum(clean.size(), 0.f);
      for (size_t k = 1; k < clean.size(); k++) cum[k] = cum[k - 1] + len(clean[k] - clean[k - 1]);
      float L = cum.back();
      if (L < 0.05f) return;
      float c = L * weight;
      int eid = (int)edge.size();
      edge.push_back({a, b, c, weight, std::move(clean), std::move(cum)});
      node[a].out.push_back({b, eid, c});
      node[b].out.push_back({a, eid, c});
    }
    bool nearHop(int a, int b) const {
      if (a == b) return true;
      for (const Adj &e1 : node[a].out) {
        if (e1.to == b) return true;
        for (const Adj &e2 : node[e1.to].out)
          if (e2.to == b) return true;
      }
      return false;
    }
    void build() {
      const WalkNet &wn = life.net;
      std::vector<std::vector<int>> walkHash(CX * CZ);
      std::vector<int> remap(wn.node.size(), -1);
      std::vector<int> walkKinds;
      node.reserve(wn.node.size() + gMap.node.size());
      walkKinds.reserve(wn.node.size());

      // 1) Import WalkNet nodes with 0.5 m 3D welding (heals coincident Central Park path vertices).
      for (size_t i = 0; i < wn.node.size(); i++) {
        vec3 p = wn.node[i].p;
        int ax = std::max(0, std::min(CX - 1, (int)floorf((p.x - MAP_X0) / CELL)));
        int bz = std::max(0, std::min(CZ - 1, (int)floorf((p.z - MAP_Z0) / CELL)));
        int found = -1;
        for (int dz = -1; dz <= 1 && found < 0; dz++)
          for (int dx = -1; dx <= 1 && found < 0; dx++) {
            int nx = ax + dx, nz = bz + dz;
            if (nx < 0 || nx >= CX || nz < 0 || nz >= CZ) continue;
            for (int u : walkHash[nz * CX + nx])
              if (len(node[u].p - p) < 0.5f) {
                found = u;
                break;
              }
          }
        if (found >= 0) {
          remap[i] = found;
        } else {
          int u = (int)node.size();
          node.push_back({p, false, {}});
          walkKinds.push_back(0);
          walkHash[bz * CX + ax].push_back(u);
          remap[i] = u;
        }
      }
      const int walkNodeN = (int)node.size();
      for (size_t i = 0; i < wn.link.size(); i++) {
        const WalkNet::Link &l = wn.link[i];
        if (l.rev <= (int)i) continue;
        int a = remap[l.a], b = remap[l.b];
        if (a == b) continue;
        walkKinds[a] |= 1 << l.kind;
        walkKinds[b] |= 1 << l.kind;
        // Dedicated pedestrian paths, park drives, plazas, bridge walkways & piers have full priority (1.0);
        // curbside sidewalks/crosswalks get a slight 1.12 weight so straight street runs stay cleanly on the road centreline.
        const float w = (l.kind == WalkNet::SIDE || l.kind == WalkNet::CROSS || l.kind == WalkNet::TOWN) ? 1.12f : 1.0f;
        addEdge(a, b, {node[a].p, node[b].p}, w);
      }

      // 2) Heal Central Park footpath crossings & Bethesda Terrace ramp/stairs.
      const int parkMask = (1 << WalkNet::PATH) | (1 << WalkNet::DRIVE);
      for (int u = 0; u < walkNodeN; u++) {
        if (!(walkKinds[u] & parkMask)) continue;
        vec3 p = node[u].p;
        if (!inPark(p.x, p.z)) continue;
        int ax = std::max(0, std::min(CX - 1, (int)floorf((p.x - MAP_X0) / CELL)));
        int bz = std::max(0, std::min(CZ - 1, (int)floorf((p.z - MAP_Z0) / CELL)));
        for (int dz = -1; dz <= 1; dz++)
          for (int dx = -1; dx <= 1; dx++) {
            int nx = ax + dx, nz = bz + dz;
            if (nx < 0 || nx >= CX || nz < 0 || nz >= CZ) continue;
            for (int v : walkHash[nz * CX + nx]) {
              if (v <= u || !(walkKinds[v] & parkMask)) continue;
              if (len(node[v].p - p) < 5.5f && !nearHop(u, v)) addEdge(u, v, {p, node[v].p}, 1.0f);
            }
          }
      }
      auto nearestWalk = [&](vec3 q, float maxD) {
        int best = -1;
        float bd = maxD;
        int ax = std::max(0, std::min(CX - 1, (int)floorf((q.x - MAP_X0) / CELL)));
        int bz = std::max(0, std::min(CZ - 1, (int)floorf((q.z - MAP_Z0) / CELL)));
        for (int dz = -1; dz <= 1; dz++)
          for (int dx = -1; dx <= 1; dx++) {
            int nx = ax + dx, nz = bz + dz;
            if (nx < 0 || nx >= CX || nz < 0 || nz >= CZ) continue;
            for (int u : walkHash[nz * CX + nx]) {
              float d = len(node[u].p - q);
              if (d < bd) {
                bd = d;
                best = u;
              }
            }
          }
        return best;
      };
      if (walkNodeN > 0) {
        int mallN = nearestWalk({544.f, terrainY(544.f, -1134.f), -1134.f}, 10.f);
        int terrM = nearestWalk({544.f, terrainY(544.f, -1161.f), -1161.f}, 12.f);
        int northW = nearestWalk({532.f, terrainY(532.f, -1246.f), -1246.f}, 10.f);
        int northE = nearestWalk({556.f, terrainY(556.f, -1246.f), -1246.f}, 10.f);
        if (mallN >= 0 && terrM >= 0) addEdge(mallN, terrM, {node[mallN].p, node[terrM].p}, 1.0f);
        if (terrM >= 0 && northW >= 0) addEdge(terrM, northW, {node[terrM].p, {532.f, terrainY(532.f, -1200.f), -1200.f}, node[northW].p}, 1.0f);
        if (terrM >= 0 && northE >= 0) addEdge(terrM, northE, {node[terrM].p, {556.f, terrainY(556.f, -1200.f), -1200.f}, node[northE].p}, 1.0f);
      }

      // 3) Import all gMap roads as undirected (ignoring one-way driving directions & turn restrictions).
      const int roadBase = (int)node.size();
      for (const Junction &j : gMap.node) node.push_back({j.p, true, {}});
      for (const Road &r : gMap.road) {
        std::vector<vec3> pts;
        if (r.p.size() > 2) {
          pts.reserve(r.p.size());
          for (size_t k = 1; k + 1 < r.p.size(); k++) pts.push_back(r.p[k]);
        }
        addEdge(roadBase + r.n0, roadBase + r.n1, std::move(pts), 1.0f);
      }

      // 4) Stitch road junctions to nearby same-elevation WalkNet nodes (one per quadrant so connectors stay inside the junction).
      if (walkNodeN > 0) {
        if (gMap.grid[A7][66] >= 0) {
          int e7 = nearestWalk({440.f, terrainY(440.f, -1420.f), -1420.f}, 10.f);
          if (e7 >= 0) addEdge(e7, roadBase + gMap.grid[A7][66], {node[e7].p, node[roadBase + gMap.grid[A7][66]].p}, 1.0f);
        }
        if (gMap.grid[A6][66] >= 0) {
          int e6 = nearestWalk({616.f, terrainY(616.f, -1420.f), -1420.f}, 10.f);
          if (e6 >= 0) addEdge(e6, roadBase + gMap.grid[A6][66], {node[e6].p, node[roadBase + gMap.grid[A6][66]].p}, 1.0f);
        }
        for (size_t i = 0; i < gMap.node.size(); i++) {
          const Junction &j = gMap.node[i];
          const float R = std::max(j.rx, j.rz) + 12.f;
          int best[4] = {-1, -1, -1, -1};
          float bd[4] = {R, R, R, R};
          int ax = std::max(0, std::min(CX - 1, (int)floorf((j.p.x - MAP_X0) / CELL)));
          int bz = std::max(0, std::min(CZ - 1, (int)floorf((j.p.z - MAP_Z0) / CELL)));
          for (int dz = -1; dz <= 1; dz++)
            for (int dx = -1; dx <= 1; dx++) {
              int nx = ax + dx, nz = bz + dz;
              if (nx < 0 || nx >= CX || nz < 0 || nz >= CZ) continue;
              for (int u : walkHash[nz * CX + nx]) {
                vec3 d = node[u].p - j.p;
                if (fabsf(d.y) > 3.5f) continue;
                float dist = len(flat(d));
                int q = (d.x >= 0 ? 1 : 0) | (d.z >= 0 ? 2 : 0);
                if (dist < bd[q]) {
                  bd[q] = dist;
                  best[q] = u;
                }
              }
            }
          for (int q = 0; q < 4; q++)
            if (best[q] >= 0) addEdge(roadBase + (int)i, best[q], {j.p, node[best[q]].p}, 1.12f);
        }
      }

      // 5) Index edges into spatial cells for fast snapping.
      cell.assign(CX * CZ, {});
      for (int eid = 0; eid < (int)edge.size(); eid++) {
        const Edge &e = edge[eid];
        int last = -1;
        for (size_t k = 1; k < e.pts.size(); k++) {
          vec3 a = e.pts[k - 1], d = e.pts[k] - a;
          float segL = len(d);
          int steps = std::max(1, (int)ceilf(segL / 14.f));
          for (int s = 0; s <= steps; s++) {
            vec3 p = a + d * ((float)s / steps);
            int c = cellOf(p.x, p.z);
            if (c != last && (cell[c].empty() || cell[c].back() != eid)) cell[c].push_back(eid);
            last = c;
          }
        }
      }
    }
    void ensure() { std::call_once(built, [this] { build(); }); }

    Hit projectEdge(int eid, vec3 p, float yWeight) const {
      const Edge &e = edge[eid];
      Hit best;
      best.eid = eid;
      for (size_t k = 1; k < e.pts.size(); k++) {
        vec3 a = e.pts[k - 1], ab = e.pts[k] - a;
        float L2 = dot(ab, ab);
        float t = L2 > 1e-6f ? sat(dot(p - a, ab) / L2) : 0.f;
        vec3 q = a + ab * t;
        vec3 d = p - q;
        float sc = sqrtf(d.x * d.x + d.z * d.z + (yWeight * d.y) * (yWeight * d.y));
        if (sc < best.score) {
          best.score = sc;
          best.pt = q;
          best.s = e.cum[k - 1] + (e.cum[k] - e.cum[k - 1]) * t;
        }
      }
      return best;
    }
    std::vector<Hit> snap(vec3 p, float yWeight, int maxCand = 4) const {
      std::vector<Hit> cand;
      auto consider = [&](int eid) {
        for (const Hit &h : cand)
          if (h.eid == eid) return;
        Hit h = projectEdge(eid, p, yWeight);
        if (h.score < 1e17f) cand.push_back(h);
      };
      int ax = std::max(0, std::min(CX - 1, (int)floorf((p.x - MAP_X0) / CELL)));
      int bz = std::max(0, std::min(CZ - 1, (int)floorf((p.z - MAP_Z0) / CELL)));
      for (int rad : {2, 5}) {
        cand.clear();
        for (int dz = -rad; dz <= rad; dz++)
          for (int dx = -rad; dx <= rad; dx++) {
            int nx = ax + dx, nz = bz + dz;
            if (nx < 0 || nx >= CX || nz < 0 || nz >= CZ) continue;
            for (int eid : cell[nz * CX + nx]) consider(eid);
          }
        if (!cand.empty()) {
          std::sort(cand.begin(), cand.end(), [](const Hit &a, const Hit &b) { return a.score < b.score; });
          if (cand[0].score < rad * CELL) break;
        }
      }
      if (cand.empty()) {
        Hit best;
        for (int eid = 0; eid < (int)edge.size(); eid++) {
          Hit h = projectEdge(eid, p, yWeight);
          if (h.score < best.score) best = h;
        }
        if (best.eid >= 0) cand.push_back(best);
      }
      if (cand.empty()) return cand;
      float cut = cand[0].score + 14.f;
      std::vector<Hit> out;
      for (const Hit &h : cand) {
        if (h.score > cut || (int)out.size() >= maxCand) break;
        out.push_back(h);
      }
      return out;
    }
    static void pushUnique(std::vector<vec3> &out, vec3 p) {
      if (out.empty() || len(flat(out.back() - p)) > 0.35f) out.push_back(p);
    }
    static vec3 evalEdge(const Edge &e, float s) {
      if (e.pts.size() < 2) return e.pts.empty() ? vec3{0, 0, 0} : e.pts[0];
      s = clampf(s, 0.f, e.cum.back());
      size_t k = 1;
      while (k + 1 < e.pts.size() && e.cum[k] < s) k++;
      float segL = e.cum[k] - e.cum[k - 1];
      float t = segL > 1e-4f ? (s - e.cum[k - 1]) / segL : 0.f;
      return lerp(e.pts[k - 1], e.pts[k], t);
    }
    static void appendSlice(std::vector<vec3> &out, const Edge &e, float s0, float s1) {
      pushUnique(out, evalEdge(e, s0));
      if (s0 <= s1) {
        for (size_t k = 1; k + 1 < e.pts.size(); k++)
          if (e.cum[k] > s0 + 0.1f && e.cum[k] < s1 - 0.1f) pushUnique(out, e.pts[k]);
      } else {
        for (size_t k = e.pts.size() - 1; k-- > 1;)
          if (e.cum[k] < s0 - 0.1f && e.cum[k] > s1 + 0.1f) pushUnique(out, e.pts[k]);
      }
      pushUnique(out, evalEdge(e, s1));
    }
    std::vector<vec3> route(vec3 from, vec3 to) {
      ensure();
      if (node.empty() || edge.empty()) return {};
      // Saved map pins (or unloaded bridge clicks) may carry y == 0 even on NJ plateau or over the Hudson bridge.
      const bool weakToY = fabsf(to.y) < 0.01f && (to.x < NJ_SHORE || inRiver(to.x, to.z));
      auto starts = snap(from, 4.f);
      auto goals = snap(to, weakToY ? 0.25f : 4.f);
      if (starts.empty() || goals.empty()) return {};

      float bestTotal = 1e18f;
      bool direct = false;
      int directS = -1, directG = -1;
      for (int si = 0; si < (int)starts.size(); si++)
        for (int gi = 0; gi < (int)goals.size(); gi++)
          if (starts[si].eid == goals[gi].eid) {
            const Edge &e = edge[starts[si].eid];
            float c = len(flat(from - starts[si].pt)) + fabsf(starts[si].s - goals[gi].s) * e.weight + len(flat(goals[gi].pt - to));
            if (c < bestTotal) {
              bestTotal = c;
              direct = true;
              directS = si;
              directG = gi;
            }
          }

      const size_t N = node.size();
      std::vector<float> g(N, 1e18f);
      std::vector<int> prevN(N, -1), prevE(N, -1), startOf(N, -1);
      std::vector<float> goalExit(N, 1e18f);
      std::vector<int> goalOf(N, -1);
      for (int gi = 0; gi < (int)goals.size(); gi++) {
        const Hit &gh = goals[gi];
        const Edge &e = edge[gh.eid];
        float pen = len(flat(gh.pt - to)), L = e.cum.back();
        float cA = gh.s * e.weight + pen, cB = (L - gh.s) * e.weight + pen;
        if (cA < goalExit[e.a]) {
          goalExit[e.a] = cA;
          goalOf[e.a] = gi;
        }
        if (cB < goalExit[e.b]) {
          goalExit[e.b] = cB;
          goalOf[e.b] = gi;
        }
      }

      typedef std::pair<float, int> Q;
      std::vector<Q> h;
      h.reserve(1024);
      auto push = [&](float f, int u) {
        h.push_back({-f, u});
        std::push_heap(h.begin(), h.end());
      };
      auto heur = [&](int u) { return len(flat(node[u].p - to)); };
      for (int si = 0; si < (int)starts.size(); si++) {
        const Hit &sh = starts[si];
        const Edge &e = edge[sh.eid];
        float pen = len(flat(from - sh.pt)), L = e.cum.back();
        float cA = pen + sh.s * e.weight, cB = pen + (L - sh.s) * e.weight;
        if (cA < g[e.a]) {
          g[e.a] = cA;
          prevN[e.a] = -1;
          prevE[e.a] = sh.eid;
          startOf[e.a] = si;
          push(cA + heur(e.a), e.a);
        }
        if (cB < g[e.b]) {
          g[e.b] = cB;
          prevN[e.b] = -1;
          prevE[e.b] = sh.eid;
          startOf[e.b] = si;
          push(cB + heur(e.b), e.b);
        }
      }

      int bestGoalNode = -1;
      while (!h.empty()) {
        std::pop_heap(h.begin(), h.end());
        float f = -h.back().first;
        int u = h.back().second;
        h.pop_back();
        if (f >= bestTotal) break;
        float gu = g[u];
        if (f - heur(u) > gu + 1e-3f) continue;
        if (goalOf[u] >= 0 && gu + goalExit[u] < bestTotal) {
          bestTotal = gu + goalExit[u];
          bestGoalNode = u;
          direct = false;
        }
        for (const Adj &a : node[u].out) {
          float ng = gu + a.cost;
          if (ng < g[a.to] && ng + heur(a.to) < bestTotal) {
            g[a.to] = ng;
            prevN[a.to] = u;
            prevE[a.to] = a.edge;
            startOf[a.to] = -1;
            push(ng + heur(a.to), a.to);
          }
        }
      }

      std::vector<vec3> out;
      pushUnique(out, from);
      if (direct) {
        appendSlice(out, edge[starts[directS].eid], starts[directS].s, goals[directG].s);
      } else if (bestGoalNode >= 0) {
        std::vector<std::pair<int, int>> hops;  // (node_entered, edge_id)
        int cur = bestGoalNode;
        while (prevN[cur] >= 0 && hops.size() < 8000) {
          hops.push_back({cur, prevE[cur]});
          cur = prevN[cur];
        }
        std::reverse(hops.begin(), hops.end());
        const Hit &sh = starts[startOf[cur]];
        const Edge &e0 = edge[sh.eid];
        appendSlice(out, e0, sh.s, cur == e0.a ? 0.f : e0.cum.back());
        int u = cur;
        for (auto &hop : hops) {
          const Edge &e = edge[hop.second];
          if (u == e.a) {
            for (size_t k = 1; k < e.pts.size(); k++) pushUnique(out, e.pts[k]);
          } else {
            for (size_t k = e.pts.size() - 1; k-- > 0;) pushUnique(out, e.pts[k]);
          }
          u = hop.first;
        }
        const Hit &gh = goals[goalOf[bestGoalNode]];
        const Edge &eL = edge[gh.eid];
        appendSlice(out, eL, bestGoalNode == eL.a ? 0.f : eL.cum.back(), gh.s);
      } else {
        return {};
      }
      pushUnique(out, to);
      return out;
    }
  };
  FootNav footNav;

  // ---- the way to go: worked out beside the frame, since it can take milliseconds ----
  std::vector<vec3> way, nextWay;
  std::future<std::vector<vec3>> job, nextJob;
  float wayT = 9;
  vec3 wayTo{1e9f, 0, 0}, wayAsk{1e9f, 0, 0};
  vec3 nextFrom{1e9f, 0, 0}, nextTo{1e9f, 0, 0}, nextAskFrom{1e9f, 0, 0}, nextAskTo{1e9f, 0, 0};
  bool wayFoot = true, wayAskFoot = true, wayDirect = false, nextDirect = false;
  size_t wayAt = 0;
  bool footMode(int m) const { return m == PM_FOOT || m == PM_BOARD || (m != PM_CAR && m != PM_BIKE && wayAskFoot); }
  std::vector<vec3> footRoute(vec3 from, vec3 to) { return footNav.route(from, to); }
  void routing(float dt, vec3 from, vec3 head, bool foot) {
    bool on = gDash.goalOn || gDash.pinOn;
    vec3 to = gDash.goalOn ? gDash.goal : gDash.pin;
    bool direct = gDash.goalOn && (gDash.goalDirect || gDash.goalAerial);
    wayT += dt;
    if (job.valid() && job.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
      way = job.get();
      wayTo = wayAsk;
      wayFoot = wayAskFoot;
      wayDirect = false;
      wayAt = 0;
    }
    if (nextJob.valid() && nextJob.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
      nextWay = nextJob.get();
      nextFrom = nextAskFrom;
      nextTo = nextAskTo;
      nextDirect = false;
    }
    if (!on) {
      way.clear();
      nextWay.clear();
      rn = 0;
      wayTo.x = nextFrom.x = nextTo.x = 1e9f;
      wayT = 9;
      return;
    }
    if (direct) {
      way = {from, to};
      wayTo = to;
      wayDirect = true;
      wayAt = 0;
    } else {
      float off = 0;
      if (way.size() > 1) {
        float best = 1e18f;
        size_t at = wayAt;
        for (size_t i = wayAt; i + 1 < way.size() && i < wayAt + 24; i++) {
          vec3 e = flat(way[i + 1] - way[i]), d = flat(from - way[i]);
          float t = sat(dot(d, e) / std::max(1e-3f, dot(e, e))), q = len(d - e * t);
          if (q < best) {
            best = q;
            at = i;
          }
        }
        wayAt = at;
        off = best;
      }
      if (!job.valid() && (wayDirect || foot != wayFoot || len(to - wayTo) > 4 || wayT > 1.6f || (off > 30 && wayT > .5f))) {
        wayT = 0;
        wayAsk = to;
        wayAskFoot = foot;
        job = std::async(std::launch::async, [this, from, to, head, foot] {
          if (foot) {
            auto w = footNav.route(from, to);
            if (!w.empty()) return w;
          }
          auto w = gMap.route(from, to, head);
          if (!w.empty()) return w;
          vec3 q = to;
          float d = 1e9f;
          for (auto &n : gMap.node)
            if (len(flat(n.p - to)) < d) {
              d = len(flat(n.p - to));
              q = n.p;
            }
          return gMap.route(from, q, head);
        });
      }
    }
    if (gDash.goalOn && gDash.nextGoalOn) {
      vec3 na = gDash.goal, nb = gDash.nextGoal;
      if (direct) {
        nextWay = {na, nb};
        nextFrom = na;
        nextTo = nb;
        nextDirect = true;
      } else if (!nextJob.valid() && (nextDirect || len(na - nextFrom) > 4 || len(nb - nextTo) > 4)) {
        vec3 app = flat(na - from);
        if (way.size() >= 2 && len(flat(way.back() - na)) < 35.f) {
          for (size_t k = way.size() - 1; k > 0; k--) {
            vec3 d = flat(way.back() - way[k - 1]);
            if (len(d) > 8.f) {
              app = d;
              break;
            }
          }
        }
        vec3 appDir = len(app) > 1e-3f ? norm(app) : vec3{0, 0, 0};
        nextAskFrom = na;
        nextAskTo = nb;
        nextJob = std::async(std::launch::async, [na, nb, appDir] {
          auto w = gMap.route(na, nb, appDir);
          if (!w.empty()) return w;
          vec3 qa = na, qb = nb;
          float da = 1e9f, db = 1e9f;
          for (auto &n : gMap.node) {
            float d0 = len(flat(n.p - na)), d1 = len(flat(n.p - nb));
            if (d0 < da) {
              da = d0;
              qa = n.p;
            }
            if (d1 < db) {
              db = d1;
              qb = n.p;
            }
          }
          w = gMap.route(qa, qb, appDir);
          if (!w.empty()) return w;
          return std::vector<vec3>{na, nb};
        });
      }
    } else {
      nextWay.clear();
      nextFrom.x = nextTo.x = 1e9f;
    }
    std::vector<vec2> np;
    if (gDash.goalOn && gDash.nextGoalOn) {
      if (nextWay.size() > 1 && len(flat(nextFrom - gDash.goal)) < 12.f && len(flat(nextTo - gDash.nextGoal)) < 12.f) {
        for (const vec3 &v : nextWay)
          if (np.empty() || len(vec2{v.x, v.z} - np.back()) > 2.5f) np.push_back({v.x, v.z});
      } else {
        np = {{gDash.goal.x, gDash.goal.z}, {gDash.nextGoal.x, gDash.nextGoal.z}};
      }
    }
    std::vector<vec2> p;
    if (len(flat(to - from)) > (direct ? 6.f : 14.f) && way.size() > 1) {
      for (size_t i = wayAt + 1; i < way.size(); i++) p.push_back({way[i].x, way[i].z});
      vec2 me{from.x, from.z};
      if (!p.empty() && len(p[0] - me) > 1) p.insert(p.begin(), me);
      std::vector<vec2> q;
      for (vec2 v : p)
        if (q.empty() || len(v - q.back()) > 2.5f) q.push_back(v);
      p.swap(q);
    }
    vb.clear();
    if (np.size() > 1) {
      unsigned ncol = gDash.goalCol == 0x48c4ff ? 0x3b9cd8u : 0xc89a38u;
      dashedBand(np, 16.f, 10.f, 2.9f, 2.6f, Ink::C(0x1b1403, .92f));
      dashedBand(np, 16.f, 10.f, 1.8f, 1.5f, Ink::C(ncol, .92f));
    }
    if (p.size() > 1) {
      unsigned acol = gDash.goalOn ? (gDash.goalCol ? gDash.goalCol : WAY) : 0xff5fa8u;
      band(p, 3.4f, 3.1f, Ink::C(0x1b1403));
      band(p, 2.2f, 1.9f, Ink::C(acol));
    }
    rn = (GLsizei)vb.size();
    if (rn) {
      glBindBuffer(GL_ARRAY_BUFFER, rbo);
      glBufferData(GL_ARRAY_BUFFER, vb.size() * sizeof(V), vb.data(), GL_STREAM_DRAW);
    }
  }

  // ---- smart route-following query for the 3D compass ----
  enum NextTurn { NT_NONE = 0, NT_STRAIGHT, NT_LEFT, NT_RIGHT, NT_UTURN };
  struct CompassNav {
    bool active = false;
    bool aerial = false;
    bool isPin = false;
    bool turnSoon = false;
    bool hasNext = false;
    int nextTurn = NT_NONE;
    vec3 aimPos{0, 0, 0};
    vec3 targetPos{0, 0, 0};
    vec3 nextPos{0, 0, 0};
    float distM = 0.f;
    unsigned col = WAY;
  };
  CompassNav compassNav(const Snap &s) const {
    CompassNav out;
    if (!gDash.goalOn && !gDash.pinOn) return out;
    out.active = true;
    out.isPin = !gDash.goalOn && gDash.pinOn;
    out.targetPos = gDash.goalOn ? gDash.goal : gDash.pin;
    out.col = gDash.goalOn ? (gDash.goalCol ? gDash.goalCol : WAY) : 0xff5fa8u;
    out.aerial = gDash.goalOn && gDash.goalAerial;
    out.hasNext = gDash.goalOn && gDash.nextGoalOn;
    out.nextPos = gDash.nextGoal;

    bool vehDirect = false;
    if (s.veh >= 0 && s.veh < VEH_MAX && s.veh_[s.veh].kind >= 0) {
      int cls = VEH[s.veh_[s.veh].kind].cls;
      vehDirect = (cls == VC_AIRCRAFT || cls == VC_BOAT);
    }
    const bool direct = out.aerial || (gDash.goalOn && gDash.goalDirect) || s.mode == PM_SWIM || s.mode == PM_GLIDE || vehDirect;
    const float flatD = len(flat(out.targetPos - s.pos));
    const float fullD = len(out.targetPos - s.pos);
    out.aimPos = out.targetPos;
    out.distM = out.aerial ? fullD : flatD;

    auto sampleAlong = [&](size_t seg, float segT, float dist) -> vec3 {
      vec3 cur = lerp(way[seg], way[seg + 1], segT);
      float left = dist;
      float segLen = len(flat(way[seg + 1] - cur));
      if (left <= segLen) return segLen > 1e-3f ? lerp(cur, way[seg + 1], left / segLen) : way[seg + 1];
      left -= segLen;
      for (size_t i = seg + 1; i + 1 < way.size(); i++) {
        float l = len(flat(way[i + 1] - way[i]));
        if (left <= l) return l > 1e-3f ? lerp(way[i], way[i + 1], left / l) : way[i + 1];
        left -= l;
      }
      return way.back();
    };

    if (!direct && way.size() >= 2 && len(flat(wayTo - out.targetPos)) <= 25.f && flatD >= 28.f) {
      size_t lo = wayAt > 2 ? wayAt - 2 : 0;
      size_t hi = std::min(way.size() - 1, wayAt + 24);
      float best = 1e18f, bestT = 0.f;
      size_t bestI = lo;
      for (size_t i = lo; i + 1 <= hi; i++) {
        vec3 e = flat(way[i + 1] - way[i]), d = flat(s.pos - way[i]);
        float t = sat(dot(d, e) / std::max(1e-3f, dot(e, e)));
        float q = len(d - e * t);
        if (q < best) {
          best = q;
          bestI = i;
          bestT = t;
        }
      }
      if (best <= 45.f) {
        vec3 proj = lerp(way[bestI], way[bestI + 1], bestT);
        float rem = len(flat(way[bestI + 1] - proj));
        for (size_t i = bestI + 1; i + 1 < way.size(); i++) rem += len(flat(way[i + 1] - way[i]));
        out.distM = std::max(flatD, rem);

        float sp = len(flat(s.vel));
        float L = footMode(s.mode) ? clampf(16.f + sp * 1.4f, 16.f, 34.f) : clampf(24.f + sp * 1.6f, 24.f, 65.f);
        vec3 aim = sampleAlong(bestI, bestT, L);

        // Anticipate upcoming sharp bends (> ~35 deg) before reaching the corner.
        float acc = len(flat(way[bestI + 1] - proj));
        for (size_t i = bestI + 1; i + 1 < way.size() && acc < L + 20.f; i++) {
          vec3 d0 = flat(way[i] - way[i - 1]), d1 = flat(way[i + 1] - way[i]);
          if (len(d0) > 1.f && len(d1) > 1.f && dot(norm(d0), norm(d1)) < .82f) {
            out.turnSoon = true;
            float blend = smooth(L + 20.f, 8.f, acc);
            vec3 postTurn = sampleAlong(bestI, bestT, acc + 22.f);
            aim = lerp(aim, postTurn, blend);
            break;
          }
          acc += len(d1);
        }
        if (len(flat(aim - s.pos)) > 4.f) out.aimPos = aim;
      }
    }

    if (out.hasNext && flatD < 260.f) {
      vec3 inD = flat(out.targetPos - s.pos);
      if (!direct && way.size() >= 2 && len(flat(way.back() - out.targetPos)) < 35.f) {
        for (size_t k = way.size() - 1; k > 0; k--) {
          vec3 d = flat(way.back() - way[k - 1]);
          if (len(d) > 10.f) {
            inD = d;
            break;
          }
        }
      }
      vec3 outD = flat(out.nextPos - out.targetPos);
      if (!direct && nextWay.size() >= 2 && len(flat(nextWay.front() - out.targetPos)) < 35.f) {
        for (size_t k = 1; k < nextWay.size(); k++) {
          vec3 d = flat(nextWay[k] - nextWay.front());
          if (len(d) > 12.f) {
            outD = d;
            break;
          }
        }
      }
      if (len(inD) > 1e-3f && len(outD) > 1e-3f) {
        vec3 a = norm(inD), b = norm(outD);
        float c = dot(a, b);
        float crossY = a.x * b.z - a.z * b.x;  // +1 = right, -1 = left in GRIDLOCK's world basis
        if (c < -.65f)
          out.nextTurn = NT_UTURN;
        else if (c < .84f)
          out.nextTurn = crossY > 0 ? NT_RIGHT : NT_LEFT;
        else
          out.nextTurn = NT_STRAIGHT;
      }
    }
    return out;
  }

  // ---- blips ----
  static int iconOf(int b) {
    static const int k[] = {IC_DOT, IC_FLAG, IC_PHONE, IC_COP,  IC_CAR,   IC_SPRAY, IC_PISTOL, IC_CROSS, IC_SHIELD,
                            IC_JOB, IC_RAMP, IC_CASH,  IC_SKULL, IC_SMILE, IC_BOARD, IC_HOME,   IC_CROSS, IC_HOME,
                            IC_STAR, IC_FLAME, IC_TAPE, IC_TAPE};
    return b >= 0 && b < BI_N ? k[b] : (int)IC_DOT;
  }
  static bool pale(unsigned c) {
    vec3 k = rgb(c);
    return k.x * .3f + k.y * .6f + k.z * .1f > .42f;
  }
  void blip(float x, float y, const Blip &b, float t, float sz, float dy = 0, float a = 1) {
    if (b.icon == BI_COP) {
      bool r = fmodf(t, .5f) < .25f;
      ink.disc(x, y, sz * .42f, Ink::C(r ? 0xff3b2a : 0x3d7bff, a), sz * .12f, Ink::C(Ink::NIGHT));
      ink.disc(x, y, sz * .8f, Ink::C(r ? 0xff3b2a : 0x3d7bff, .18f * a));
      return;
    }
    if (b.icon == BI_DOT) {
      ink.disc(x, y, sz * .40f, Ink::C(b.col, a), sz * .12f, Ink::C(Ink::NIGHT));
      return;
    }
    if (b.icon == BI_GOAL) {
      float q = fmodf(t, 1.1f) / 1.1f;
      ink.ring(x, y, sz * (.5f + .8f * q), 1.8f, Ink::C(b.col, (1 - q) * a));
    }
    vec4 dark = Ink::C(Ink::NIGHT, a), c = Ink::C(b.col, a);
    vec4 rim = b.done ? Ink::C(0x46c872, a) : dark;
    if (b.done) {
      vec3 d = lerp(vec3{c.x, c.y, c.z}, rgb(0x2c3038), .58f);
      c = {d.x, d.y, d.z, c.w};
    }
    ink.box(x - sz * .56f, y - sz * .56f, sz * 1.12f, sz * 1.12f, sz * .30f, c, {0, 0, 0, -1}, sz * .09f, rim);
    vec4 fg = b.icon == BI_HOSPITAL ? Ink::C(0xd93025, a)
            : b.icon == BI_PHARMACY ? Ink::C(0x169c54, a)
            : b.done                ? Ink::C(Ink::PAPER, .75f * a)
            : pale(b.col)           ? dark
                                    : Ink::C(Ink::PAPER, a);
    if (b.initials)
      ink.text(FN_CAPS, sz * (b.initials[1] ? .62f : .83f), x, y, fg, b.initials, 0);
    else
      ink.icon(iconOf(b.icon), x, y, sz * .74f, fg);
    if (b.done) {
      float bx = x + sz * .44f, by = y - sz * .44f;
      ink.disc(bx, by, sz * .30f, Ink::C(0x24b458, a), sz * .07f, dark);
      ink.icon(IC_CHECK, bx, by, sz * .40f, Ink::C(Ink::PAPER, a));
    }
    if (fabsf(dy) > 5.5f) {
      Ink::Fx f;
      f.ol = 1.2f;
      ink.icon(IC_CHEV, x + sz * .82f, y + (dy > 0 ? -1.f : 1.f) * sz * .14f, sz * .52f, Ink::C(Ink::PAPER, a), f, dy > 0 ? 0 : PI);
    }
  }
  void nextGoalBlip(float x, float y, unsigned col, float sz, float dy = 0, float a = 1) {
    vec4 dark = Ink::C(Ink::NIGHT, a), rim = Ink::C(col, a);
    ink.box(x - sz * .56f, y - sz * .56f, sz * 1.12f, sz * 1.12f, sz * .30f, dark, {0, 0, 0, -1}, sz * .13f, rim);
    ink.icon(IC_FLAG, x, y, sz * .66f, Ink::C(col, .95f * a));
    if (fabsf(dy) > 5.5f) {
      Ink::Fx f;
      f.ol = 1.2f;
      ink.icon(IC_CHEV, x + sz * .82f, y + (dy > 0 ? -1.f : 1.f) * sz * .14f, sz * .52f, Ink::C(Ink::PAPER, a), f, dy > 0 ? 0 : PI);
    }
  }
  float zoom = 150, lead = 0;
  double clock = 0;
  // The round window at the lower left: up is where the camera looks.
  void radar(const Snap &s, const View &v, float dt, float cx, float cy, float r, float a) {
    clock += dt;
    const float t = (float)clock;
    float sp = len(flat(s.vel));
    bool ride = s.mode == PM_CAR || s.mode == PM_BIKE;
    zoom = damp(zoom, ride ? 135 + 4.2f * sp : s.mode == PM_BOARD ? 105 + 3 * sp : 90 + 3 * sp, 1.6f, dt);
    lead = damp(lead, ride ? .34f : .12f, 2, dt);
    vec3 f = v.at - v.eye;
    float yaw = atan2f(f.z, f.x);
    vec3 to = flat(f);
    routing(dt, s.pos, sp > 3 ? norm(flat(s.vel)) : norm(to), footMode(s.mode));
    Eye e;
    e.k = r / zoom;
    e.a = -PI / 2 - yaw;
    e.mid = {cx, cy};
    vec2 fw{cosf(yaw), sinf(yaw)};
    e.at = vec2{s.pos.x, s.pos.z} + fw * (lead * zoom);
    if (a < .02f) return;
    ink.shade(cx - r - 5, cy - r - 2, 2 * r + 10, 2 * r + 12, r + 6, 9, Ink::C(0, .45f));
    ink.disc(cx, cy, r + 5, Ink::C(Ink::NIGHT));
    ink.disc(cx, cy, r, Ink::C(WATER));
    render(e, r - .5f);
    if (gDash.search) {
      vec2 q = e.to({gDash.searchAt.x, gDash.searchAt.z});
      float R_ = gDash.searchR * e.k, d = len(q - e.mid);
      if (d < R_ + r) {
        int m = 40;
        for (int i = 0; i < m; i++) {
          float u = TAU * i / m, w = TAU * (i + .55f) / m;
          vec2 A{q.x + cosf(u) * R_, q.y + sinf(u) * R_}, B{q.x + cosf(w) * R_, q.y + sinf(w) * R_};
          if (len(A - e.mid) < r - 2 && len(B - e.mid) < r - 2) ink.line(A, B, 2, Ink::C(fmodf(t, 1) < .5f ? 0xff4b3a : 0x4b86ff, .9f));
        }
      }
    }
    ink.ring(cx, cy, r - 1, 5, Ink::C(0, .20f));
    ink.ring(cx, cy, r + 2.2f, 4.6f, Ink::C(Ink::NIGHT));
    ink.ring(cx, cy, r + 3.4f, 1.3f, Ink::C(Ink::CAB, .95f));
    std::vector<vec2> contacts;
    auto show = [&](const Blip &b, bool rim, float sz) {
      vec2 q = e.to({b.p.x, b.p.z}), d = q - e.mid;
      float L = len(d), R_ = r - sz * .34f;
      if (L > R_) {
        if (!rim) return;
        q = e.mid + d * (R_ / L);
      }
      if (b.initials) {
        // Search alternately clockwise and anticlockwise along the rim.
        float angle = atan2f(d.y, d.x);
        for (int i = 1; i <= 24; ++i) {
          bool free = true;
          for (vec2 p : contacts) if (len(q - p) < 27) free = false;
          if (free) break;
          float a = angle + (i % 2 ? 1 : -1) * ((i+1)/2) * 28.f / R_;
          q = e.mid + vec2{cosf(a), sinf(a)} * R_;
        }
        contacts.push_back(q);
      }
      blip(q.x, q.y, b, t, sz * (L > R_ ? .88f : 1), L > R_ ? 0 : b.p.y - s.pos.y);
    };
    for (auto &b : fixed)
      if (len(flat(b.p - s.pos)) < zoom * 1.5f) show(b, b.edge, 15);
    for (auto &b : gDash.blips)
      if (b.icon != BI_COP && !b.initials) show(b, b.edge, b.icon == BI_DOT ? 13 : 16);
    for (auto &b : gDash.blips)
      if (b.icon == BI_COP) show(b, b.edge, 14);
    if (gDash.pinOn) {
      vec2 q = e.to({gDash.pin.x, gDash.pin.z}), d = q - e.mid;
      if (len(d) > r - 5) q = e.mid + d * ((r - 5) / len(d));
      Ink::Fx k;
      k.ol = 1.8f;
      ink.icon(IC_PIN, q.x, q.y - 7, 20, Ink::C(0xff5fa8), k);
    }
    for (auto &b : gDash.blips)
      if (b.initials) show(b, true, 22);
    if (gDash.goalOn && gDash.nextGoalOn) {
      vec2 q = e.to({gDash.nextGoal.x, gDash.nextGoal.z}), d = q - e.mid;
      float L = len(d), R_ = r - 14.f * .34f;
      bool rimmed = L > R_;
      if (rimmed) q = e.mid + d * (R_ / L);
      nextGoalBlip(q.x, q.y, gDash.goalCol ? gDash.goalCol : 0xffc531u, rimmed ? 12.5f : 14.f, rimmed ? 0 : gDash.nextGoal.y - s.pos.y, rimmed ? .86f : 1.f);
    }
    if (gDash.goalOn) show({gDash.goal, gDash.goalCol ? gDash.goalCol : 0xffc531u, BI_GOAL, true, nullptr}, true, 18);
    vec2 n_ = norm(vec2{-cosf(-PI / 2 - e.a), sinf(-PI / 2 - e.a)});
    float na = -PI / 2 + e.a;
    n_ = {cosf(na), sinf(na)};
    ink.disc(cx + n_.x * (r + 2), cy + n_.y * (r + 2), 8.5f, Ink::C(Ink::CAB), 1.4f, Ink::C(Ink::NIGHT));
    ink.text(FN_CAPS, 11.5f, cx + n_.x * (r + 2), cy + n_.y * (r + 2), Ink::C(Ink::NIGHT), "N", 0);
    vec2 me = e.to({s.pos.x, s.pos.z});
    Ink::Fx fx;
    fx.ol = 1.8f;
    fx.drop = 1.2f;
    ink.icon(IC_ARROW, me.x, me.y, 17, Ink::C(0xffffff), fx, s.heading + e.a + PI / 2);
  }

  // ---- the big map ----
  vec2 look{0, 0}, cur{640, 360};
  float mag = .3f, magTo = .3f, openT = 0;
  bool drag = false, moved = false;
  vec2 grabAt{0, 0}, grabLook{0, 0};
  Eye eye;
  std::string flash;
  float flashT = 9;
  struct Box {
    float x, y, w, h;
  };
  enum LegAct {
    LA_NONE = 0,
    LA_PAN_UP,
    LA_PAN_DOWN,
    LA_PAN_LEFT,
    LA_PAN_RIGHT,
    LA_ZOOM_OUT,
    LA_ZOOM_IN,
    LA_OK,
    LA_TRAVEL,
    LA_CYCLE,
    LA_DELIVER,
    LA_RESET,
    LA_BACK
  };
  struct LegHit {
    Box b;
    int act;
  };
  std::vector<LegHit> legHits;
  bool legPress = false;
  int legHeld = LA_NONE;
  float legHoldT = 0;
  struct TravelDest {
    const char *name;
    vec3 blipP, landP;
    float yaw;
    int icon;
    unsigned col;
    bool home;
  };
  std::vector<Box> used, travelBoxes;
  Box travelPanel{0, 0, 0, 0}, deliverBox{0, 0, 0, 0};
  int travelHover = -1, travelIdx = -1;
  bool deliverHover = false;
  static bool inBox(vec2 p, const Box &b) { return p.x >= b.x && p.x < b.x + b.w && p.y >= b.y && p.y < b.y + b.h; }
  int legendAt(vec2 p) const {
    for (const auto &h : legHits)
      if (inBox(p, h.b)) return h.act;
    return LA_NONE;
  }
  static bool legRepeatable(int a) { return a >= LA_PAN_UP && a <= LA_ZOOM_IN; }
  void legNudge(int act) {
    const float step = 96.f / mag;
    switch (act) {
      case LA_PAN_UP:
        look.y -= step;
        break;
      case LA_PAN_DOWN:
        look.y += step;
        break;
      case LA_PAN_LEFT:
        look.x -= step;
        break;
      case LA_PAN_RIGHT:
        look.x += step;
        break;
      case LA_ZOOM_OUT:
        magTo = std::max(least(), magTo / 1.3f);
        break;
      case LA_ZOOM_IN:
        magTo = std::min(2.4f, magTo * 1.3f);
        break;
      default:
        break;
    }
  }
  void legHoldStep(int act, float dt) {
    const float step = dt * 620.f / mag;
    switch (act) {
      case LA_PAN_UP:
        look.y -= step;
        break;
      case LA_PAN_DOWN:
        look.y += step;
        break;
      case LA_PAN_LEFT:
        look.x -= step;
        break;
      case LA_PAN_RIGHT:
        look.x += step;
        break;
      case LA_ZOOM_OUT:
        magTo = std::max(least(), magTo * expf(-1.7f * dt));
        break;
      case LA_ZOOM_IN:
        magTo = std::min(2.4f, magTo * expf(1.7f * dt));
        break;
      default:
        break;
    }
  }
  static std::vector<TravelDest> travelDests() {
    std::vector<TravelDest> d;
    for (int i = 0; i < HOME_N; ++i) {
      const auto &h = HOMES[i];
      if (places.ownsHome(i)) d.push_back({h.name, h.p, h.arrival(), i ? h.yaw : 0.f, BI_HOME, HOME_GREEN, true});
    }
    // Iconic fast-travel landmarks across Manhattan & NJ
    d.push_back({"TIMES SQUARE",   {422.f, 1.f, 76.f},     {422.f, 1.f, 76.f},     0.f,      BI_GOAL, 0xffc531, false});
    d.push_back({"CENTRAL PARK",   {536.f, 2.f, -1040.f},  {536.f, 2.f, -1040.f},  0.f,      BI_GOAL, 0x5fe07a, false});
    d.push_back({"HUDSON PIERS",   {-676.f, 1.f, 8.f},     {-676.f, 1.f, 8.f},     0.f,      BI_GOAL, 0x4aa8ff, false});
    d.push_back({"CASINO CITY",    {-1975.f, NJ_Y + 1.f, -1755.f}, {-1975.f, NJ_Y + 1.f, -1755.f}, 0.f, BI_GOAL, 0xff8ad0, false});
    for (int i = 0; i < SPOT_N; i++)
      if (missions.beaten >> i & 1) d.push_back({SPOTS[i].name, SPOTS[i].p, SPOTS[i].p, 0.f, BI_SKATE, 0xff8ad0, false});
    return d;
  }
  static const char *travelBlock() {
    if (missions.cur >= 0) return "FINISH THE JOB FIRST";
    if (hero.heat > 0) return "LOSE THE POLICE FIRST";
    if (hero.dead || hero.busted || hero.mode == PM_RAGDOLL || places.busy()) return "CAN'T TRAVEL RIGHT NOW";
    return nullptr;
  }
  int travelAtCur(const std::vector<TravelDest> &dests) const {
    int best = -1;
    float bd = 16;
    Eye e = view();
    for (int i = 0; i < (int)dests.size(); i++) {
      float d = len(e.to({dests[i].blipP.x, dests[i].blipP.z}) - cur);
      if (d < bd) {
        bd = d;
        best = i;
      }
    }
    return best;
  }
  bool travelTo(const TravelDest &d) {
    if (const char *why = travelBlock()) {
      flash = why;
      flashT = 0;
      return false;
    }
    const long cost = freeroam.fastTravelCost();
    if (cost > 0 && hero.cash < cost) {
      flash = fmt("NEED $%ld FOR FAST TRAVEL", cost);
      flashT = 0;
      return false;
    }
    if (cost > 0) places.spend(cost);
    vec3 land = d.landP;
    float yaw = d.yaw;
    const char *name = d.name;
    unsigned col = d.col;
    bool home = d.home;
    places.dip([land, yaw, name, col, home] {
      if (hero.mode == PM_ENTER) player.stopEnter();
      if (hero.veh >= 0) {
        Vehicle &c = cars.v[hero.veh];
        c.driver = DR_NONE;
        c.in = VehCtl();
        c.in.hand = true;
      }
      W.stream(land, {0, 0, 0}, true);
      vec3 q = Player::freeNear(onLand(land), land.y + .8f);
      player.toFoot(q, yaw);
      player.board = true;
      sk8.cb = Combo();
      sk8.tow = -1;
      mcam.init = false;
      mcam.yaw = cam.yaw = hero.yaw;
      traffic.last.x += 1e6f;
      if (gDash.pinOn && len(flat(gDash.pin - q)) < 30.f) gDash.pinOn = false;
      gDash.say(name, home ? "Home sweet home" : DS_NAME[districtAt(q)], col, 2.6f);
    });
    return true;
  }
  bool room(float x, float y, float w, float h, bool keep = true) {
    for (auto &b : used)
      if (x < b.x + b.w && b.x < x + w && y < b.y + b.h && b.y < y + h) return false;
    if (keep) used.push_back({x, y, w, h});
    return true;
  }
  float least() const { return std::max(ink.H / (MAP_Z1 - MAP_Z0 + 60), ink.W / (MAP_X1 - MAP_X0 + 260)); }
  void open(vec3 p) {
    openT = 0;
    look = {p.x, p.z};
    magTo = .62f;
    mag = .9f;
    drag = false;
    cur = {ink.W * .5f, ink.H * .5f};
    travelBoxes.clear();
    travelPanel = {0, 0, 0, 0};
    deliverBox = {0, 0, 0, 0};
    travelHover = travelIdx = -1;
    deliverHover = false;
    legHits.clear();
    legPress = false;
    legHeld = LA_NONE;
    legHoldT = 0;
  }
  // One frame of handling it. mv: held direction keys; zm: +1 in, -1 out; mouse in canvas units; press is held, click a finished press that did not drag.
  // Returns: 0 nothing, 1 pin set, 2 pin removed, 3 quick travel started, 4 blocked, 5 cycled travel spot, 6 reset to player, 7 back, 8 Murray's delivery.
  int steer(float dt, vec2 mv, float zm, float wheel, vec2 mouse, bool mouseMoved, bool press, bool click, bool ok, bool travel = false, bool cycle = false,
            bool deliver = false) {
    openT += dt;
    flashT += dt;
    int snd_ = 0;
    const auto dests = travelDests();
    const int legUnder = legendAt(mouse);
    if (mouseMoved && (drag || legUnder == LA_NONE)) cur = mouse;
    bool legClick = false;
    int legAct = LA_NONE;
    if (press && !drag && !legPress) {
      if (legUnder != LA_NONE) {
        legPress = true;
        legHeld = legUnder;
        legHoldT = 0;
        if (legRepeatable(legHeld)) legNudge(legHeld);
      } else {
        drag = true;
        moved = false;
        grabAt = cur;
        grabLook = look;
      }
    }
    if (legPress && press && legRepeatable(legHeld)) {
      legHoldT += dt;
      if (legHoldT > .30f) legHoldStep(legHeld, dt);
    }
    if (click) {
      if (legPress && legHeld != LA_NONE) {
        legAct = legHeld;
        legClick = true;
      } else if (legUnder != LA_NONE && !drag && !moved) {
        legAct = legUnder;
        legClick = true;
      }
    }
    if (legClick && legRepeatable(legAct) && !legPress) legNudge(legAct);
    bool lOk = ok, lTravel = travel, lCycle = cycle, lDeliver = deliver, lClick = click && !legClick;
    bool legBack = false;
    if (legClick) {
      switch (legAct) {
        case LA_OK:
          lOk = true;
          break;
        case LA_TRAVEL:
          lTravel = true;
          break;
        case LA_CYCLE:
          lCycle = true;
          break;
        case LA_DELIVER:
          lDeliver = true;
          break;
        case LA_RESET:
          look = {hero.p.x, hero.p.z};
          cur = {ink.W * .5f, ink.H * .5f};
          snd_ = 6;
          break;
        case LA_BACK:
          legBack = true;
          break;
        default:
          break;
      }
    }
    magTo = clampf(magTo * expf(zm * 1.7f * dt + wheel * .12f), least(), 2.4f);
    vec2 before = view().back(cur);
    mag = damp(mag, magTo, 12, dt);
    vec2 after = view().back(cur);
    if (openT > .4f) look = look + (before - after);  // zooms about the cursor
    if (len(mv) > 0) {
      look = look + mv * (dt * 620 / mag);
    }
    if (!press) drag = false;
    if (drag) {
      if (len(cur - grabAt) > 5) moved = true;
      if (moved) look = grabLook - (cur - grabAt) * (1 / mag);
    }
    if (!press) {
      legPress = false;
      legHeld = LA_NONE;
      legHoldT = 0;
    }
    if (legBack) return 7;
    float x0 = MAP_X0 - 130, x1 = MAP_X1 + 130, z0 = MAP_Z0 - 30, z1 = MAP_Z1 + 30;
    look.x = clampf(look.x, x0, x1);
    look.y = clampf(look.y, z0, z1);
    travelHover = -1;
    for (int i = 0; i < (int)travelBoxes.size() && i < (int)dests.size(); i++)
      if (inBox(cur, travelBoxes[i])) {
        travelHover = i;
        break;
      }
    deliverHover = inBox(cur, deliverBox);
    if (lDeliver) {
      if (const char *why = travelBlock()) {
        flash = why;
        flashT = 0;
        return 4;
      }
      if (missions.owns.empty()) {
        flash = "BUY A RIDE AT MURRAY'S FIRST";
        flashT = 0;
        return 4;
      }
      return 8;
    }
    if (lCycle && !dests.empty()) {
      travelIdx = (travelIdx + 1) % (int)dests.size();
      look = {dests[travelIdx].blipP.x, dests[travelIdx].blipP.z};
      look.x = clampf(look.x, x0, x1);
      look.y = clampf(look.y, z0, z1);
      cur = view().to({dests[travelIdx].blipP.x, dests[travelIdx].blipP.z});
      return 5;
    }
    if (lTravel) {
      int ti = travelHover >= 0 ? travelHover : travelAtCur(dests);
      if (ti >= 0) return travelTo(dests[ti]) ? 3 : 4;
      Eye e = view();
      for (int i = 0; i < SPOT_N; i++)
        if (!(missions.beaten >> i & 1) && len(e.to({SPOTS[i].p.x, SPOTS[i].p.z}) - cur) < 16) {
          flash = "CLEAR THIS SPOT TO QUICK TRAVEL";
          flashT = 0;
          return 4;
        }
    }
    if ((lClick && !moved) || lOk) {
      if (deliverHover) {
        if (const char *why = travelBlock()) {
          flash = why;
          flashT = 0;
          return 4;
        }
        if (missions.owns.empty()) {
          flash = "BUY A RIDE AT MURRAY'S FIRST";
          flashT = 0;
          return 4;
        }
        return 8;
      }
      if (travelHover >= 0) return travelTo(dests[travelHover]) ? 3 : 4;
      if (lClick && !moved && inBox(cur, travelPanel)) return 0;
      vec2 w = view().back(cur);
      if (gDash.pinOn && len(view().to({gDash.pin.x, gDash.pin.z}) - cur) < 16) {
        gDash.pinOn = false;
        flash = "PIN REMOVED";
        snd_ = 2;
      } else {
        vec3 p{w.x, 0, w.y};
        float bd = 15;
        auto near = [&](const Blip &b) {
          float d = len(view().to({b.p.x, b.p.z}) - cur);
          if (d < bd) {
            bd = d;
            p = b.p;
          }
        };
        for (auto &b : fixed) near(b);
        for (auto &b : gDash.blips)
          if (b.icon != BI_COP) near(b);
        // Match the hover priority when a contact overlaps another icon.
        bd = 15;
        for (auto &b : gDash.blips)
          if (b.initials) near(b);
        p.y = CasinoCity::contains(p) ? NJ_Y : std::max(0.f, W.ground(p.x, p.z, 200).y);
        gDash.pin = p;
        gDash.pinOn = true;
        flash = "PIN SET";
        snd_ = 1;
      }
      flashT = 0;
      wayT = 9;
    }
    return snd_;
  }
  Eye view() const {
    Eye e;
    e.at = look;
    e.k = mag;
    e.a = 0;
    e.mid = {ink.W * .5f, ink.H * .5f};
    return e;
  }
  void name(Face f, float sz, vec2 at, vec4 c, const std::string &s, float rot, float track, float pad = 3, bool must = false, float ol = 2) {
    vec2 q = eye.to(at);
    float w = ink.width(f, sz, s, track) + pad * 2, h = sz * .9f + pad * 2;
    if (rot != 0) std::swap(w, h);
    if (q.x + w < 0 || q.y + h < 0 || q.x - w > ink.W || q.y - h > ink.H) return;
    if (!room(q.x - w * .5f, q.y - h * .5f, w, h) && !must) return;
    Ink::Fx fx;
    fx.ol = ol;
    fx.oc = Ink::C(0x17161c, .85f);
    fx.track = track;
    Ink::Turn t(ink, q.x, q.y, rot);
    ink.text(f, sz, q.x, q.y, c, s, 0, fx);
  }
  void big(const Snap &s, float dt) {
    clock += dt;
    const float t = (float)clock, W_ = ink.W, H = ink.H, a = smooth(0, .22f, openT);
    eye = view();
    routing(dt, s.pos, {0, 0, 0}, footMode(s.mode));
    ink.box(0, 0, W_, H, 0, Ink::C(WATER));
    render(eye, 0);
    used.clear();
    const float k = mag;
    // panels first, so that names keep clear of them
    const float lw = 196, lx = W_ - lw - 24;
    std::vector<std::pair<int, std::string>> leg;
    std::vector<unsigned> lc;
    static const char *what[] = {"",         "Destination", "Story job",   "Police", "Vehicle", "Spray shop", "Weapons", "Hospital", "Police station",
                                 "Side job", "Stunt jump",  "Export yard", "Enemy",  "Friend",  "Skate spot", "Home",    "Apothecary", "Home for sale",
                                 "Speed trap", "Smash board", "Lost tape", "Secret tape"};
    bool anyDone = false;
    auto note = [&](const Blip &b) {
      if (b.done) anyDone = true;
      if (b.icon <= 0 || b.icon >= BI_N) return;
      for (auto &q : leg)
        if (q.first == b.icon) return;
      leg.push_back({b.icon, what[b.icon]});
      lc.push_back(b.icon == BI_SPEED ? 0x42b8ff : b.col);
    };
    if (gDash.goalOn) note({gDash.goal, gDash.goalCol ? gDash.goalCol : 0xffc531u, BI_GOAL, true, nullptr});
    for (auto &b : gDash.blips)
      if (!b.done) note(b);
    for (auto &b : gDash.blips)
      if (b.done) note(b);
    for (auto &b : fixed) note(b);
    const bool showNextLeg = gDash.goalOn && gDash.nextGoalOn;
    const int extra = (showNextLeg ? 1 : 0) + (gDash.pinOn ? 1 : 0) + (anyDone ? 1 : 0);
    const float lh = 62 + (leg.size() + 1 + extra) * 23.f, ly = 24;
    const auto dests = travelDests();
    const char *blocked = travelBlock();
    const float tx = 24, ty = 114, tw = 228;
    const float rowH = std::min(24.f, (H - ty - 62 - 254) / std::max<size_t>(1, dests.size()));
    const float delH = 30.f;
    const float th = 58 + dests.size() * rowH + delH + (blocked ? 22.f : 8.f);
    travelPanel = {tx, ty, tw, th};
    travelBoxes.clear();
    for (size_t i = 0; i < dests.size(); i++) travelBoxes.push_back({tx + 8, ty + 46 + i * rowH, tw - 16, rowH});
    deliverBox = {tx + 8, ty + 50 + dests.size() * rowH, tw - 16, delH - 4};
    // City Mastery card tucked cleanly under Quick Travel
    const float mx = tx, my = ty + th + 10.f, mw = tw, mh = 134.f;
    used.push_back({tx - 4, ty - 4, tw + 8, th + mh + 18});
    used.push_back({lx - 4, ly - 4, lw + 8, lh + 8});
    used.push_back({0, 0, 330, 104});
    used.push_back({0, H - 62, W_, 62});
    for (auto &b : fixed) {
      vec2 q = eye.to({b.p.x, b.p.z});
      used.push_back({q.x - 11, q.y - 11, 22, 22});
    }
    for (auto &b : gDash.blips) {
      vec2 q = eye.to({b.p.x, b.p.z});
      used.push_back({q.x - 11, q.y - 11, 22, 22});
    }
    // names: places, then districts, then streets where there is room
    for (int tier = 0; tier < (k > .7f ? 2 : 1); tier++)
      for (auto &m : marks)
        if (m.tier == tier) name(FN_CAPS, tier ? 11.5f : 13, m.p, Ink::C(tier ? 0xf0dcb4 : 0xffe2a0), m.name, 0, .02f, 4);
    struct D {
      const char *n;
      vec2 p;
    };
    static const D ds[] = {
        {"HELL'S KITCHEN", {-60, -330}}, {"THEATER DISTRICT", {440, -228}}, {"GARMENT DISTRICT", {330, 720}},    {"MIDTOWN", {790, 114}},
        {"MIDTOWN EAST", {1300, -420}},  {"TURTLE BAY", {1580, 114}},       {"PALISADE HEIGHTS", {-1600, -520}}, {"HUDSON PIERS", {-420, 560}},
        {"HUDSON FREIGHT", {-138,1160}}, {"LANTERN DISTRICT", {1060,1160}}, {"SOUTH VILLAGE", {648,1540}}, {"BATTERY PROMENADE", {616,1860}},
        {"HAMILTON HEIGHTS", {680,-1770}}, {"NORTHWOOD PARK", {680,-2040}},
        {"MURRAY HILL", {1320, 800}},    {"UPPER WEST SIDE", {-88, -1180}}, {"UPPER EAST SIDE", {1320, -1180}},  {"PALISADE NORTH", {-1600, -1240}},
        {"CASINO CITY", {-1960, -1690}}, {"PALISADE AIRPARK", {-2060, 110}}, {"SOUTH PORT", {-1230, 880}}};
    for (int i = 0; i < 2; i++)
      name(FN_CAPS, 14, {AIRFIELD[i].x, AIRFIELD[i].z}, Ink::C(Ink::CAB), i ? "PALISADE AIRFIELD" : "HUDSON MUNICIPAL", 0, .02f, 3, true);
    for (auto &d : ds) name(FN_MARK, clampf(24 * sqrtf(k / .5f), 17, 38), d.p, Ink::C(0xffffff, .80f), d.n, 0, .06f, 5);
    for (float z : {k < .55f ? 40.f : -330.f, 560.f})
      if (k >= .55f || z < 100) name(FN_DIN, 27, {-900, z}, Ink::C(0x7fb4c9, .9f), "HUDSON RIVER", -PI / 2, .30f, 4);
    name(FN_DIN, 24, {1960, 40}, Ink::C(0x7fb4c9, .9f), "EAST RIVER", -PI / 2, .30f, 2);
    name(FN_CAPS, 12, {2046, -720}, Ink::C(0xd4e8c8, .9f), "ROOSEVELT ISLAND", -PI / 2, .06f, 3);
    const float fs = clampf(10.5f * sqrtf(k / .45f), 9.6f, 15);
    auto road = [&](vec2 at, const std::string &s_, float hw, float rot, float tr) {
      bool in = 2 * hw * k > fs * .72f;
      name(FN_DIN, fs, at, in ? Ink::C(0x1d1a20) : Ink::C(Ink::PAPER, .86f), s_, rot, tr, 1.5f, false, in ? 0 : 2);
    };  // on the road itself where it is wide enough, outlined where it is not
    int step = k > 1.1f ? 3 : k > .55f ? 6 : 9;
    for (int i = 0; i < AV_N; i++)
      for (int n_ = ST_HI - (i * 2) % step; n_ > ST_LO; n_ -= step)
        if (streetNode(i,n_) && streetNode(i,n_-1)) road({avX(i), stZ(n_) + ST_P * .5f}, AV_NAME[i], avHW(i), -PI / 2, .04f);
    for (int n_ = 56; n_ > 35; n_ -= step) {
      vec2 at{bwayX(stZ(n_) + 38), stZ(n_) + 38}, q = eye.to(at);
      if (room(q.x - 12, q.y - 34, 24, 68, false)) road(at, "BROADWAY", BWAY_HW, atan2f(BWAY_D.y, BWAY_D.x), .05f);
    }
    int each = k > .8f ? 2 : k > .42f ? 4 : 6;
    bool all = k > .30f;
    for (int n_ = ST_HI; n_ >= ST_LO; n_--) {
      bool wide = stHW(n_) > 7;
      if (!all && !wide && n_ % 5) continue;
      for (int i = n_ % 2; i < AV_N - 1; i += each)
        if (streetNode(i,n_) && streetNode(i+1,n_) && !(n_ == 47 && i == A10))
          road({avX(i) + AV_P * .5f, stZ(n_)}, fmt(k > .5f ? "%s %d ST" : "%s%d", i < A5 ? "W" : "E", n_), stHW(n_), 0, .02f);
    }
    for (int i = 0; i < 3; i++)
      for (float z : {-1010.f, -350.f, 300.f}) road({NJ_AV[i], z}, NJ_AV_NAME[i], NJ_HW, -PI / 2, .04f);
    for (auto &r : gMap.road)
      if (r.kind == RK_JERSEY && k > .55f && fabsf(r.p[0].z - r.p.back().z) < 1) {
        const vec3 mid = (r.p[0] + r.p.back()) * .5f;
        if (CasinoCity::contains(mid) && k < 1.3f) {
          // Two labels along each kilometre-long street at district zoom.
          const auto &x = CasinoCity::X;
          if (!((mid.x > x[1] && mid.x < x[2]) || (mid.x > x[4] && mid.x < x[5]))) continue;
        }
        road({mid.x, mid.z}, r.name, NJ_HW, 0, .02f);
      }
    for (int i = 0; i <= CasinoCity::NX; ++i)
      road({CasinoCity::X[i], -1687.5f}, CasinoCity::avenues[i], NJ_HW, -PI / 2, .04f);
    road({-1346, -1785}, "OCEAN CITY DR", NJ_HW, -PI / 2, .04f);
    for (float z : {-600.f, 430.f, 920.f}) road({RIVER_RD, z}, "RIVER RD", NJ_HW, -PI / 2, .04f);
    for (float z : {(BR_Z + AIRFIELD[1].z) * .5f, 300.f}) road({AIRPORT_RD, z}, "AIRPORT RD", NJ_HW, -PI / 2, .04f);
    road({-1880.f, IND_ST_S}, "FOUNDRY BLVD", NJ_HW, 0, .02f);
    road({-2300.f, IND_ST_M}, "FREIGHT AVE", NJ_HW, 0, .02f);
    road({IND_WEST_X, -300.f}, "AIRPARK LOOP", NJ_HW, -PI / 2, .04f);
    road({-1340.f, 920.f}, "SOUTH CLIFF RD", NJ_HW, -PI / 2, .03f);
    for (float z : {-300.f, 600.f}) road({EDR_X, z}, "EAST RIVER DR", EDR_HW, -PI / 2, .04f);
    // what is where
    if (gDash.search) {
      vec2 q = eye.to({gDash.searchAt.x, gDash.searchAt.z});
      ink.disc(q.x, q.y, gDash.searchR * k, Ink::C(0xff4b3a, .13f));
      ink.ring(q.x, q.y, gDash.searchR * k, 2, Ink::C(fmodf(t, 1) < .5f ? 0xff4b3a : 0x4b86ff, .9f));
    }
    const Blip *hover = nullptr;
    float hd = 13;
    const bool onPanel = inBox(cur, travelPanel);
    auto show = [&](const Blip &b, float z) {
      vec2 q = eye.to({b.p.x, b.p.z});
      if (q.x < -20 || q.y < -20 || q.x > W_ + 20 || q.y > H + 20) return;
      blip(q.x, q.y, b, t, z);
      float d = len(q - cur);
      if (!onPanel && b.name && d < hd) {
        hd = d;
        hover = &b;
      }
    };
    for (auto &b : fixed) show(b, 18);
    for (auto &b : gDash.blips) if (!b.initials) show(b, 18);
    hd = 15;
    for (auto &b : gDash.blips) if (b.initials) show(b, 23);
    if (travelHover >= 0 && travelHover < (int)dests.size()) {
      vec2 q = eye.to({dests[travelHover].blipP.x, dests[travelHover].blipP.z});
      if (q.x > -30 && q.y > -30 && q.x < W_ + 30 && q.y < H + 30) {
        float u = fmodf(t, 1.1f) / 1.1f;
        ink.ring(q.x, q.y, 11 + 18 * u, 2.2f, Ink::C(dests[travelHover].col, 1 - u));
      }
    }
    const Blip curGoalB{gDash.goal, gDash.goalCol ? gDash.goalCol : 0xffc531u, BI_GOAL, true, showNextLeg ? "CHECKPOINT" : "DESTINATION"};
    const Blip nextGoalB{gDash.nextGoal, gDash.goalCol ? gDash.goalCol : 0xffc531u, BI_GOAL, true, "NEXT CHECKPOINT"};
    if (showNextLeg) {
      vec2 q = eye.to({gDash.nextGoal.x, gDash.nextGoal.z});
      if (q.x >= -20 && q.y >= -20 && q.x <= W_ + 20 && q.y <= H + 20) {
        nextGoalBlip(q.x, q.y, nextGoalB.col, 16);
        float d = len(q - cur);
        if (!onPanel && d < hd) {
          hd = d;
          hover = &nextGoalB;
        }
      }
    }
    if (gDash.goalOn) show(curGoalB, 21);
    if (gDash.pinOn) {
      vec2 q = eye.to({gDash.pin.x, gDash.pin.z});
      Ink::Fx f;
      f.ol = 2;
      f.drop = 2;
      ink.icon(IC_PIN, q.x, q.y - 13, 30, Ink::C(0xff5fa8), f);
    }
    {
      vec2 q = eye.to({s.pos.x, s.pos.z});
      float u = fmodf(t, 1.4f) / 1.4f;
      ink.ring(q.x, q.y, 8 + 22 * u, 2, Ink::C(0xffffff, 1 - u));
      Ink::Fx f;
      f.ol = 2.4f;
      f.drop = 2;
      ink.icon(IC_ARROW, q.x, q.y, 24, Ink::C(Ink::CAB), f, s.heading + PI / 2);
    }
    // cursor, and what lies under it
    vec2 w = eye.back(cur);
    const float wy = w.x < njShoreX(w.y) ? terrainY(w.x,w.y)
                   : (fabsf(w.y - BR_Z) < 16 && w.x < BR_X0) ? std::max(5.f, bridgeY(w.x))
                   : (inRiver(w.x,w.y) && !onFill(w.x, w.y)) ? WATER_Y
                                                                   : 0.f;
    vec3 w3{w.x, wy, w.y};
    if (!onPanel) {
      for (int i = 0; i < 4; i++) {
        vec2 d{i == 0 ? 1.f : i == 1 ? -1.f : 0.f, i == 2 ? 1.f : i == 3 ? -1.f : 0.f};
        ink.line(cur + d * 7.f, cur + d * 20.f, 4.4f, Ink::C(Ink::NIGHT, .9f));
        ink.line(cur + d * 8.f, cur + d * 19.f, 2, Ink::C(0xffffff));
      }
    }
    const bool hoverTravel = hover && (hover->icon == BI_HOME || (hover->icon == BI_SKATE && hover->done));
    int hoverTrap = -1;
    if (hover && hover->icon == BI_SPEED && hover->name) {
      for (int i = 0; i < SPEED_TRAP_N; i++)
        if (std::strcmp(SPEED_TRAPS[i].name, hover->name) == 0) {
          hoverTrap = i;
          break;
        }
    }
    if (hover) {
      float nw = ink.width(FN_CAPS, 14, hover->name);
      float cw = hover->done ? ink.width(FN_CAPS, 11.5f, "CLEARED") + 28 : 0;
      const std::string ttag = std::string(gGamepadActive ? "[X] " : "[F] ") + "TRAVEL";
      float tw_ = (hoverTravel && !blocked) ? ink.width(FN_CAPS, 11.5f, ttag) + 18 : 0;
      float sw = hoverTrap >= 0 ? 52.f : 0.f;
      std::string pbTxt, nextTxt, tiersTxt;
      float row2W = 0.f;
      if (hoverTrap >= 0) {
        const SpeedTrap &st = SPEED_TRAPS[hoverTrap];
        const int stars = freeroam.speedStars[hoverTrap];
        const float pb = freeroam.speedBest[hoverTrap];
        pbTxt = pb >= 1.f ? fmt("PB %.0f MPH", pb) : "NO RUN YET";
        nextTxt = stars < 3 ? fmt("NEXT: %.0f MPH", st.star[stars]) : "GOLD";
        tiersTxt = fmt("(%.0f/%.0f/%.0f)", st.star[0], st.star[1], st.star[2]);
        row2W = ink.width(FN_CAPS, 11.5f, pbTxt) + 12.f + ink.width(FN_CAPS, 11.5f, nextTxt) + 8.f + ink.width(FN_CAPS, 11.f, tiersTxt) + 22.f;
      }
      float hw = std::max(nw + sw + cw + tw_ + 22, row2W), hx = clampf(cur.x + 18, 8, W_ - hw - 8);
      float hy = hoverTrap >= 0 ? clampf(cur.y - 52, 8, H - 56) : cur.y - 38;
      ink.box(hx, hy, hw, 25, 5, Ink::C(Ink::CAB));
      ink.text(FN_CAPS, 14, hx + 11, hy + 12.5f, Ink::C(Ink::NIGHT), hover->name);
      float px = hx + 11 + nw + 8;
      if (hoverTrap >= 0) {
        const int stars = freeroam.speedStars[hoverTrap];
        const unsigned sc = FreeroamStunts::starCol(stars);
        ink.box(px, hy + 3.5f, sw - 8, 18, 4, Ink::C(Ink::NIGHT));
        for (int k = 0; k < 3; k++)
          ink.icon(IC_STAR, px + 9.f + k * 13.f, hy + 12.5f, 11.f, Ink::C(k < stars ? sc : 0x524f5a));
        px += sw;
      }
      if (hover->done) {
        ink.box(px, hy + 3.5f, cw - 8, 18, 4, Ink::C(0x1e8f48));
        ink.icon(IC_CHECK, px + 9, hy + 12.5f, 10, Ink::C(Ink::PAPER));
        ink.text(FN_CAPS, 11.5f, px + 17, hy + 12.5f, Ink::C(Ink::PAPER), "CLEARED");
        px += cw;
      }
      if (tw_ > 0) {
        ink.box(px, hy + 3.5f, tw_ - 8, 18, 4, Ink::C(Ink::NIGHT));
        ink.text(FN_CAPS, 11.5f, px + 5, hy + 12.5f, Ink::C(Ink::CAB), ttag);
      }
      if (hoverTrap >= 0) {
        const int stars = freeroam.speedStars[hoverTrap];
        const unsigned nextCol = stars < 3 ? FreeroamStunts::starCol(stars + 1) : 0xffd24a;
        const float y2 = hy + 27.f;
        ink.box(hx, y2, hw, 21, 5, Ink::C(Ink::NIGHT, .94f), {0, 0, 0, -1}, 1.f, Ink::C(Ink::CAB, .45f));
        float rx = hx + 11.f;
        ink.text(FN_CAPS, 11.5f, rx, y2 + 10.5f, Ink::C(Ink::PAPER), pbTxt);
        rx += ink.width(FN_CAPS, 11.5f, pbTxt) + 12.f;
        ink.text(FN_CAPS, 11.5f, rx, y2 + 10.5f, Ink::C(nextCol), nextTxt);
        rx += ink.width(FN_CAPS, 11.5f, nextTxt) + 8.f;
        ink.text(FN_CAPS, 11.f, rx, y2 + 10.5f, Ink::C(0xb0aa9e), tiersTxt);
      }
    }
    ink.side(0, 0, 210, H, Ink::C(Ink::NIGHT, .42f), Ink::C(Ink::NIGHT, 0));
    ink.side(W_ - 210, 0, 210, H, Ink::C(Ink::NIGHT, 0), Ink::C(Ink::NIGHT, .42f));
    ink.grad(0, 0, W_, 120, Ink::C(Ink::NIGHT, .75f), Ink::C(Ink::NIGHT, 0));
    ink.grad(0, H - 110, W_, 110, Ink::C(Ink::NIGHT, 0), Ink::C(Ink::NIGHT, .85f));
    {
      Ink::Turn tr(ink, 40, 50, -.03f);
      ink.brush(-60, 16, 312, 64, Ink::C(Ink::CAB), .37f, .98f);
      ink.text(FN_STEN, 46, 36, 48, Ink::C(Ink::NIGHT), "THE MAP", -1);
    }
    const char *st = gMap.nameAt(w3);
    std::string here = CasinoCity::contains(w3) ? "CASINO CITY, NJ" : DS_NAME[districtAt(w3)];
    if (*st) here += std::string("   ") + st;
    Ink::Fx sh;
    sh.ol = 1.6f;
    ink.text(FN_BODY, 17, 36, 92, Ink::C(Ink::PAPER), here, -1, sh);
    ink.plate(tx, ty, tw, th, .84f);
    ink.text(FN_STEN, 18.5f, tx + 14, ty + 22, Ink::C(Ink::CAB), "QUICK TRAVEL", -1);
    const int ftCost = freeroam.fastTravelCost();
    ink.text(FN_CAPS, 13.5f, tx + tw - 14, ty + 22, Ink::C(ftCost == 0 ? 0x5fe07a : Ink::PAPER),
             ftCost == 0 ? "FREE" : fmt("$%d", ftCost), 1);
    ink.checkRow(tx + 14, ty + 37, tw - 28, 3.4f, .8f);
    for (size_t i = 0; i < dests.size(); i++) {
      const auto &d = dests[i];
      const Box &bx = travelBoxes[i];
      bool hi = (int)i == travelHover;
      float cy = bx.y + bx.h * .5f;
      if (hi) ink.box(bx.x, bx.y + 1, bx.w, bx.h - 2, 5, Ink::C(blocked ? 0x3a3742 : Ink::CAB));
      blip(tx + 24, cy, {{0, 0, 0}, d.col, d.icon, false, nullptr, false}, t, 13.5f, 0, blocked ? .55f : 1.f);
      ink.fit(FN_CAPS, 13.f, tx + 42, cy, Ink::C(hi && !blocked ? Ink::NIGHT : Ink::PAPER, blocked ? .55f : 1.f), d.name, tw - 52);
    }
    // Call Murray's Delivery button inside Quick Travel panel
    {
      const bool canDel = !blocked && !missions.owns.empty();
      const bool hi = deliverHover;
      ink.box(deliverBox.x, deliverBox.y, deliverBox.w, deliverBox.h, 5,
              Ink::C(hi && canDel ? Ink::CAB : canDel ? 0x1c4a32 : 0x2c2a32, canDel ? .92f : .65f));
      ink.icon(IC_CAR, deliverBox.x + 15, deliverBox.y + deliverBox.h * .5f, 13.5f, Ink::C(hi && canDel ? Ink::NIGHT : 0x7af08a, canDel ? 1.f : .5f));
      ink.fit(FN_CAPS, 12.5f, deliverBox.x + 30, deliverBox.y + deliverBox.h * .5f,
              Ink::C(hi && canDel ? Ink::NIGHT : Ink::PAPER, canDel ? 1.f : .55f),
              missions.owns.empty() ? "MURRAY'S DELIVERY (NO RIDE)" : "CALL MURRAY'S DELIVERY [V]", deliverBox.w - 36);
    }
    if (blocked) ink.fit(FN_BODY, 13.f, tx + 14, ty + th - 14, Ink::C(0xff7a6a, .9f), blocked, tw - 26);

    // City Mastery summary card
    if (my + mh < H - 62) {
      ink.plate(mx, my, mw, mh, .84f);
      ink.text(FN_STEN, 17, mx + 14, my + 19, Ink::C(Ink::CAB), "CITY MASTERY", -1);
      ink.checkRow(mx + 14, my + 32, mw - 28, 3.f, .8f);
      auto mrow = [&](float yy_, const char *lbl, const std::string &val, unsigned col) {
        ink.text(FN_CAPS, 12.f, mx + 14, yy_, Ink::C(0xc8c2b6), lbl);
        ink.text(FN_DIN, 13.5f, mx + mw - 14, yy_, Ink::C(col), val, 1);
      };
      mrow(my + 50, "SPEED TRAPS",  fmt("%d/%d *", freeroam.totalSpeedStars(), SPEED_TRAP_N * 3), 0x42b8ff);
      mrow(my + 68, "SMASH BOARDS", fmt("%d/%d",   freeroam.boardsSmashed, SMASH_BOARD_N),        0xf5c518);
      mrow(my + 86, "STUNT JUMPS",  fmt("%d/%d",   places.jumps, JUMP_N),                         0xffc531);
      mrow(my + 104,"SKATE TAPES",  fmt("%d/%d",   places.tapes, TAPE_N),                         0xff5fa2);
      mrow(my + 122,"SECRET TAPES", fmt("%d/%d",   places.secretTapes, SECRET_TAPE_N),            0xffd24a);
    }
    ink.plate(lx, ly, lw, lh, .84f);
    ink.text(FN_STEN, 19, lx + 16, ly + 22, Ink::C(Ink::CAB), "LEGEND", -1);
    ink.checkRow(lx + 16, ly + 37, lw - 32, 3.4f, .8f);
    float yy = ly + 62;
    ink.icon(IC_ARROW, lx + 27, yy, 18, Ink::C(Ink::CAB));
    ink.text(FN_BODY, 15.5f, lx + 48, yy, Ink::C(Ink::PAPER), "You");
    for (size_t i = 0; i < leg.size(); i++) {
      yy += 23;
      blip(lx + 27, yy, {{0, 0, 0}, lc[i], leg[i].first, false, nullptr}, t, 15);
      ink.text(FN_BODY, 15.5f, lx + 48, yy, Ink::C(Ink::PAPER), leg[i].second);
    }
    if (showNextLeg) {
      yy += 23;
      nextGoalBlip(lx + 27, yy, gDash.goalCol ? gDash.goalCol : 0xffc531u, 14);
      ink.text(FN_BODY, 15.5f, lx + 48, yy, Ink::C(Ink::PAPER), "Next checkpoint");
    }
    if (gDash.pinOn) {
      yy += 23;
      Ink::Fx pf;
      pf.ol = 1.4f;
      ink.icon(IC_PIN, lx + 27, yy - 2, 18, Ink::C(0xff5fa8), pf);
      ink.text(FN_BODY, 15.5f, lx + 48, yy, Ink::C(Ink::PAPER), "Pin");
    }
    if (anyDone) {
      yy += 23;
      ink.disc(lx + 27, yy, 7.2f, Ink::C(0x24b458), 1.4f, Ink::C(Ink::NIGHT));
      ink.icon(IC_CHECK, lx + 27, yy, 9.5f, Ink::C(Ink::PAPER));
      ink.text(FN_BODY, 15.5f, lx + 48, yy, Ink::C(Ink::PAPER), "Cleared");
    }
    legHits.clear();
    float x = 28, y = H - 27;
    struct K {
      const char *k, *d;
      int act;
    };
    const char *mk1 = gGamepadActive ? "LS" : "W A S D";
    const char *mk2 = gGamepadActive ? "LT RT" : "Q E";
    const char *mk3 = gGamepadActive ? "A" : "ENTER";
    const char *mk4 = gGamepadActive ? "R3" : "R";
    const char *mk5 = gGamepadActive ? "SELECT" : "M";
    const char *mk6 = gGamepadActive ? "X" : "F";
    const char *mk7 = gGamepadActive ? "Y" : "T";
    const bool canTravelCur = travelHover >= 0 || hoverTravel || travelAtCur(dests) >= 0;
    std::vector<K> keys = {{mk1, "Move", LA_NONE},
                           {mk2, "Zoom", LA_NONE},
                           {mk3,
                            travelHover >= 0 ? "Quick travel"
                                             : gDash.pinOn && len(eye.to({gDash.pin.x, gDash.pin.z}) - cur) < 16 ? "Remove pin"
                                                                                                                 : "Set a pin",
                            LA_OK},
                           {mk7, "Travel spots", LA_CYCLE}};
    if (canTravelCur) keys.push_back({mk6, "Quick travel", LA_TRAVEL});
    if (!missions.owns.empty()) keys.push_back({"V", "Deliver ride", LA_DELIVER});
    keys.push_back({mk4, "Find me", LA_RESET});
    keys.push_back({mk5, "Back", LA_BACK});
    auto tokAct = [](const std::string &t) {
      if (t == "W" || t == "UP") return LA_PAN_UP;
      if (t == "S" || t == "DOWN") return LA_PAN_DOWN;
      if (t == "A" || t == "LEFT") return LA_PAN_LEFT;
      if (t == "D" || t == "RIGHT") return LA_PAN_RIGHT;
      if (t == "Q" || t == "LT") return LA_ZOOM_OUT;
      if (t == "E" || t == "RT") return LA_ZOOM_IN;
      return LA_NONE;
    };
    for (auto &e : keys) {
      const float startX = x;
      std::vector<std::string> toks;
      std::string tok;
      for (char c : std::string(e.k) + " ") {
        if (c == ' ') {
          if (!tok.empty()) toks.push_back(tok);
          tok.clear();
        } else
          tok += c;
      }
      for (size_t i = 0; i < toks.size(); i++) {
        int act = e.act != LA_NONE ? e.act : tokAct(toks[i]);
        unsigned face = legPress && legHeld == act && act != LA_NONE ? Ink::CAB : Ink::PAPER;
        float kw = ink.key(x, y, toks[i], 13, face);
        if (e.act == LA_NONE && act != LA_NONE) legHits.push_back({{x - 1.2f, y - 20, kw + 2.4f, 42}, act});
        x += kw + 13 * .22f;
      }
      if (!toks.empty()) x -= 13 * .22f;
      x += 8;
      const float dw = ink.width(FN_BODY, 16, e.d);
      if (e.act != LA_NONE) legHits.push_back({{startX - 2, y - 20, x + dw - startX + 8, 42}, e.act});
      ink.text(FN_BODY, 16, x, y, Ink::C(Ink::PAPER), e.d);
      x += dw + 20;
    }
    {
      float m = 200 * k > 170 ? 91.44f : 182.88f, L = m * k;
      x = W_ - 30 - L;
      ink.line({x, y + 5}, {x + L, y + 5}, 2.2f, Ink::C(Ink::PAPER));
      for (float q : {x, x + L}) ink.line({q, y}, {q, y + 6}, 2.2f, Ink::C(Ink::PAPER));
      ink.text(FN_DIN, 15, x + L * .5f, y - 6, Ink::C(Ink::PAPER), fmt("%.0f FT", m / .3048f), 0);
    }
    if (flashT < 1.5f) {
      float q = sat(flashT * 9) * sat((1.5f - flashT) * 4);
      ink.text(FN_STEN, 30, W_ * .5f, H - 92, Ink::C(flash == "PIN SET" ? 0xff8cc2 : Ink::PAPER, q), flash, 0, [] {
        Ink::Fx f;
        f.ol = 2.5f;
        f.drop = 2;
        return f;
      }());
    }
    if (a < 1) ink.box(0, 0, W_, H, 0, Ink::C(Ink::NIGHT, 1 - a));
  }
};
static Chart chart;
