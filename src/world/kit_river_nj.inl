  // ---- the river, the bridge and New Jersey --------------------------------
  // A line through the world with distances and sideways vectors; roads, railings and cables are swept along it.
  struct Way {
    std::vector<vec3> p, s;
    std::vector<float> d;
    float len_ = 0;  // s: unit vector to the right of travel, stretched on the outside of bends so that offsets stay parallel
    explicit Way(std::vector<vec3> q) : p(std::move(q)) {
      size_t n = p.size();
      s.resize(n);
      d.assign(n, 0);
      for (size_t i = 0; i < n; i++) {
        vec3 a = i ? norm(flat(p[i] - p[i - 1])) : vec3{0, 0, 0}, b = i + 1 < n ? norm(flat(p[i + 1] - p[i])) : vec3{0, 0, 0};
        if (!i) a = b;
        if (i + 1 == n) b = a;
        vec3 t = norm(a + b);
        float k = 1 / std::max(.5f, dot(t, a));
        s[i] = vec3{-t.z, 0, t.x} * k;
        if (i) d[i] = d[i - 1] + len(p[i] - p[i - 1]);
      }
      len_ = d.back();
    }
    vec3 at(float q, vec3 *dir = nullptr) const {
      size_t i = 1;
      while (i + 1 < p.size() && d[i] < q) i++;
      vec3 e = p[i] - p[i - 1];
      if (dir) *dir = norm(e);
      return p[i - 1] + e * ((q - d[i - 1]) / std::max(1e-4f, d[i] - d[i - 1]));
    }
    vec3 off(size_t i, float o, float y = 0) const { return p[i] + s[i] * o + vec3{0, y, 0}; }
    // Distance on the map from a point to the line; y gets the height there.
    float dist(vec3 q, float *y = nullptr) const {
      float bd = 1e9f;
      for (size_t i = 1; i < p.size(); i++) {
        vec3 a = p[i - 1], e = p[i] - a;
        float t = sat(((q.x - a.x) * e.x + (q.z - a.z) * e.z) / std::max(1e-5f, e.x * e.x + e.z * e.z)), dx = q.x - a.x - e.x * t, dz = q.z - a.z - e.z * t,
              D = dx * dx + dz * dz;
        if (D < bd) {
          bd = D;
          if (y) *y = a.y + e.y * t;
        }
      }
      return sqrtf(bd);
    }
  };
  // Rectangular bar between two points: w across (level), h upright.
  static void strut(MB &m, vec3 a, vec3 b, float w, float h, bool caps = false) {
    vec3 d = norm(b - a), r = fabsf(d.y) > .99f ? vec3{0, 0, 1} : norm(cross(d, vec3{0, 1, 0})), u = cross(r, d);
    vec3 R_ = r * (w * .5f), U = u * (h * .5f);
    m.quad(a - R_ + U, a + R_ + U, b + R_ + U, b - R_ + U);
    m.quad(a + R_ - U, a - R_ - U, b - R_ - U, b + R_ - U);
    m.quad(a + R_ + U, a + R_ - U, b + R_ - U, b + R_ + U);
    m.quad(a - R_ - U, a - R_ + U, b - R_ + U, b - R_ - U);
    if (caps) {
      m.quad(a - R_ - U, a + R_ - U, a + R_ + U, a - R_ + U);
      m.quad(b + R_ - U, b - R_ - U, b - R_ + U, b + R_ + U);
    }
  }
  // Single flat strip between two points, for things seen from afar.
  static void strip(MB &m, vec3 a, vec3 b, vec3 n, float w) {
    vec3 s = norm(cross(b - a, n)) * (w * .5f);
    m.quad(a - s, a + s, b + s, b - s);
  }
  // Collision under a sloping line from a to b: the top runs from a.y + up to b.y + up, the underside is down below the lower end.
  int slope(vec3 a, vec3 b, float hw, float down, float up, int surf, bool thin = false, float grow = 0) {
    vec3 e = flat(b - a);
    float L = len(e);
    if (L < .01f) return -1;
    float g = (b.y - a.y) / L, yaw = atan2f(e.z, e.x);
    vec3 c = (a + b) * .5f;
    float hl = L * .5f + grow, lo = std::min(a.y, b.y) - fabsf(g) * grow + up, hi = std::max(a.y, b.y) + fabsf(g) * grow + up;
    if (hi - lo < .004f) return solid(SOL_BOX, c, {hl, 0, hw}, yaw, lo - up - down, hi, hi, surf, thin);
    return solid(SOL_WEDGE, c, {hl, 0, hw}, g >= 0 ? yaw : yaw + PI, lo - up - down, lo, hi, surf, thin);
  }
  // A strip of surface between two offsets to the right of a line.
  void ribbon(const Way &w, size_t i0, size_t i1, float a, float b, float y, Finish f) {
    MB m = mb();
    m.st = f;
    for (size_t i = i0; i < i1; i++) m.quad(w.off(i, b, y), w.off(i + 1, b, y), w.off(i + 1, a, y), w.off(i, a, y));
  }
  // Wall swept along a line: th thick, from y0 to y1 above it.
  void wall(const Way &w, size_t i0, size_t i1, float o, float th, float y0, float y1, Finish f, Finish cap) {
    MB m = mb();
    float a = o - th * .5f, b = o + th * .5f;
    for (size_t i = i0; i < i1; i++) {
      m.st = f;
      const vec3 out = w.off(i, b, y0) - w.off(i, a, y0);
      m.quadFacing(w.off(i, b, y0), w.off(i + 1, b, y0), w.off(i + 1, b, y1), w.off(i, b, y1), out);
      m.quadFacing(w.off(i + 1, a, y0), w.off(i, a, y0), w.off(i, a, y1), w.off(i + 1, a, y1), out * -1.f);
      m.st = cap;
      m.quadFacing(w.off(i, b, y1), w.off(i + 1, b, y1), w.off(i + 1, a, y1), w.off(i, a, y1), {0, 1, 0});
    }
  }
  // Painted line along a road; dash > 0 breaks it into dashes with gaps.
  void stripe(const Way &w, float s0, float s1, float o, float wd, unsigned c, float dash = 0, float gap = 0, float y = .016f) {
    MB m = mb();
    m.st = S(c, M_PAINT, .7f);
    float s = s0;
    while (s < s1 - .2f) {
      float e = dash > 0 ? std::min(s1, s + dash) : s1;
      for (float q = s; q < e - .05f;) {
        float r = std::min(e, q + 4);
        vec3 da, db, a = w.at(q, &da), b = w.at(r, &db);
        vec3 na = norm(vec3{-da.z, 0, da.x}), nb = norm(vec3{-db.z, 0, db.x}), u{0, y, 0};
        a += na * o + u;
        b += nb * o + u;
        m.quad(a + na * (wd * .5f), b + nb * (wd * .5f), b - nb * (wd * .5f), a - na * (wd * .5f));
        q = r;
      }
      s = e + (dash > 0 ? gap : 1e9f);
    }
  }
  // Four-cornered plate of thickness th, corners counter-clockwise seen from its top.
  static void plate(MB &m, vec3 a, vec3 b, vec3 c, vec3 d, float th) {
    vec3 n = norm(cross(b - a, c - a)) * th;
    m.quad(a, b, c, d);
    m.quad(d - n, c - n, b - n, a - n);
    m.quad(a - n, b - n, b, a);
    m.quad(b - n, c - n, c, b);
    m.quad(c - n, d - n, d, c);
    m.quad(d - n, a - n, a, d);
  }
  // Rows of windows on a wall. o: bottom left, r: along it, n: out of it.
  void panes(vec3 o, vec3 r, vec3 n, float w, int nx, int ny, float ww, float wh, float y0, float fh, int seed, unsigned trim = 0) {
    MB m = facade(o, r, n);
    float bw = w / std::max(1, nx);
    for (int j = 0; j < ny; j++)
      for (int i = 0; i < nx; i++) {
        float x = i * bw + (bw - ww) * .5f, y = y0 + j * fh, u = i * 3.1f + (3.1f - ww) * .5f + seed * 31.f;
        if (trim) {
          m.st = S(trim, M_WOOD, .7f, 0, .1f);
          m.bbox({x - .1f, y - .12f, 0}, {x + ww + .1f, y, .065f}, 16);
          m.bbox({x - .1f, y + wh, 0}, {x + ww + .1f, y + wh + .1f, .065f}, 16);
          m.bbox({x - .1f, y, 0}, {x, y + wh, .065f}, 16 | 12);
          m.bbox({x + ww, y, 0}, {x + ww + .1f, y + wh, .065f}, 16 | 12);
        }
        m.st = S(0xffffff, M_WINDOW, .1f);
        m.quadUV({x, y, .048f}, {x + ww, y, .048f}, {x + ww, y + wh, .048f}, {x, y + wh, .048f}, {u, y, u + ww, y + wh});
      }
  }
  // Ship's hull, stern at local x = 0 and bow at x = L; heights are the world's. Red below the waterline.
  static void hull(MB &m, float L, float B, float yd, float rake, Finish paint, unsigned boot, int n, float full = .66f, float sheer = 0, float stern = .8f) {
    auto P = [&](float t, float v, float s) {
      float f = full - .10f * (1 - v), q = t < f ? 0 : (t - f) / (1 - f),
            w = B * .5f * powf(std::max(0.f, 1 - q * q), lerp(1.15f, .7f, v)) * lerp(stern, 1, smooth(0, .14f, t)) * lerp(.86f, 1, smooth(0, .4f, v));
      return vec3{t * (L - rake * (1 - v)), lerp(WATER_Y - 1.4f, yd + sheer * t * t, v), s * std::max(w, .04f)};
    };
    float vw = (1.4f + .45f) / (yd - WATER_Y + 1.4f);
    for (float s : {-1.f, 1.f})
      for (int k = 0; k < 2; k++) {
        m.st = k ? paint : S(boot, M_METAL, .6f);
        float a = k ? vw : 0, b = k ? 1.f : vw;
        patch(m, n, k ? 3 : 1, [&](float u, float v) { return P(s > 0 ? u : 1 - u, lerp(a, b, v), s); }, {0, 0, L, yd});
      }
    m.st = paint;
    for (int k = 0; k < 4; k++) m.quad(P(0, k * .25f, -1), P(0, k * .25f, 1), P(0, k * .25f + .25f, 1), P(0, k * .25f + .25f, -1));
  }
  static void deckTop(MB &m, float L, float B, float y, float full, float stern, float sheer, int n) {
    auto W_ = [&](float t) {
      float q = t < full ? 0 : (t - full) / (1 - full);
      return B * .5f * powf(std::max(0.f, 1 - q * q), .7f) * lerp(stern, 1, smooth(0, .14f, t));
    };
    for (int i = 0; i < n; i++) {
      float a = (float)i / n, b = (i + 1.f) / n;
      m.quad({a * L, y + sheer * a * a, W_(a)}, {b * L, y + sheer * b * b, W_(b)}, {b * L, y + sheer * b * b, -W_(b)}, {a * L, y + sheer * a * a, -W_(a)});
    }
  }
  // Six-cornered solid for a hull; p, yaw as the mesh's transform.
  void hullSolid(vec3 p, float yaw, float L, float B, float y1, int surf = SF_METAL) {
    vec3 f = yawDir(yaw), r{-f.z, 0, f.x};
    Poly q;
    for (vec2 c : {vec2{0, -.44f}, vec2{.72f, -.5f}, vec2{.99f, -.06f}, vec2{.99f, .06f}, vec2{.72f, .5f}, vec2{0, .44f}}) {
      vec3 w = p + f * (c.x * L) + r * (c.y * B);
      q.push_back({w.x, w.z});
    }
    solidPoly(q, RIVERBED, y1, surf);
  }
  // ---- the Hudson Bridge ----  steel towers, two pairs of cables, a stiffening truss, and the approach viaduct over W 57th Street
  static constexpr unsigned STEEL = 0x74868c, STEEL2 = 0x5d6f76;
  static constexpr float CAB_E = -463, CAB_W = -1352, TOWER_TOP = 116, CAB_GAP = .78f, CAB_R = .40f;
  static float cableY(float x) {  // centre of the main cables
    const float mid = (BR_TOWER_E + BR_TOWER_W) * .5f, h = (BR_TOWER_E - BR_TOWER_W) * .5f, low = bridgeY(mid) + 4.6f;
    if (x <= BR_TOWER_E && x >= BR_TOWER_W) {
      float u = (x - mid) / h;
      return low + (BR_TOWER_H - low) * u * u;
    }
    bool e = x > BR_TOWER_E;
    float x0 = e ? BR_TOWER_E : BR_TOWER_W, x1 = e ? CAB_E : CAB_W, y1 = bridgeY(x1) + .3f, u = sat((x - x0) / (x1 - x0));
    return lerp(BR_TOWER_H, y1, u) - 4 * (e ? 4.f : 9.f) * u * (1 - u);
  }
  static float cableZ(float x) {
    float t = std::max(0.f, 1 - std::min(fabsf(x - BR_TOWER_E), fabsf(x - BR_TOWER_W)) / 110);
    return 14.3f + 1.9f * t * t * (3 - 2 * t);
  }  // how far from the centre line; the planes lean out to the towers
  static bool mouth(float s, float x) { return s > 0 ? x > -559 && x < -535 : x > -566 && x < -550; }  // where a ramp breaks through the side of the deck
  static bool merge(float s, float x) { return s < 0 && x > -590 && x <= -566; }  // no kerb here: cars from the ramp swing wide into the slow lane
  static float trussDepth(float x) { return x > BR_X1 ? 0.f : x > BR_TOWER_E ? 2.4f : 5.6f; }
  Way deckWay(float x0, float x1) const {  // the deck from x1 west to x0, cut finely where it curves and at the ramps
    std::vector<float> xs;
    for (float x = x1; x > x0 + .1f; x -= x > -148 ? 5.f : 10.f) xs.push_back(x);
    xs.push_back(x0);
    for (float q : {-196.f, -535.f, -550.f, -559.f, -566.f, -590.f, BR_X1, CAB_E + 3, CAB_E - 3, CAB_W + 3, CAB_W - 3})
      if (q < x1 - .1f && q > x0 + .1f) xs.push_back(q);
    std::sort(xs.rbegin(), xs.rend());
    xs.erase(std::unique(xs.begin(), xs.end(), [](float a, float b) { return fabsf(a - b) < .2f; }), xs.end());
    std::vector<vec3> p;
    for (float x : xs) p.push_back({x, bridgeY(x), BR_Z});
    return Way(p);
  }
  // The bare steel of one tower. fine: every member as a box, else flat strips on the outside faces.
  void tower(float tx, bool fine) {
    MB m = mb();
    Finish st = S(STEEL, M_METAL, .5f), dk = S(STEEL2, M_METAL, .55f);
    const float zi = 13.5f, zo = 18.7f, HX = 4.4f;
    auto bar = [&](vec3 a, vec3 b, vec3 n, float w, float t = .32f) {
      if (fine) {
        vec3 d = norm(b - a), r = norm(cross(d, n));
        vec3 A = r * (w * .5f), N = n * (t * .5f);
        m.quad(a - A + N, a + A + N, b + A + N, b - A + N);
        m.quad(a + A - N, a - A - N, b - A - N, b + A - N);
        m.quad(a + A + N, a + A - N, b + A - N, b + A + N);
        m.quad(a - A - N, a - A + N, b - A + N, b - A - N);
      } else
        strip(m, a, b, n, w);
    };
    std::vector<float> lv = {5};
    float dkY = bridgeY(tx);
    while (lv.back() < TOWER_TOP - 5) lv.push_back(lv.back() + (lv.back() < dkY ? 8.2f : 7.6f));
    lv.back() = TOWER_TOP - 2;
    for (float s : {-1.f, 1.f}) {
      float z0 = s * zi, z1 = s * zo, cz = (z0 + z1) * .5f;
      m.st = S(0xa8a294, M_STONE, .85f, 0, 1);
      m.bbox({tx - 9, RIVERBED, BR_Z + s * 11 - (s < 0 ? 11.f : 0.f)}, {tx + 9, 4, BR_Z + s * 11 + (s > 0 ? 11.f : 0.f)});
      m.st = S(0x8c8678, M_STONE, .85f, 0, 1);
      m.bbox({tx - 7, 4, BR_Z + cz - 4.6f}, {tx + 7, 5.2f, BR_Z + cz + 4.6f});
      m.st = st;
      for (float x : {-HX, HX})
        for (float z : {z0, z1}) {
          float in = z == z0 ? s * .55f : -s * .55f;
          m.bbox({tx + x - .6f, 5, BR_Z + z + in - .55f}, {tx + x + .6f, TOWER_TOP - 1, BR_Z + z + in + .55f}, 12);
        }  // four corner posts
      for (size_t i = 0; i + 1 < lv.size(); i++) {
        float a = lv[i], b = lv[i + 1];
        m.st = st;
        for (float x : {-HX, HX}) {
          vec3 n{x > 0 ? 1.f : -1.f, 0, 0};
          float X = tx + x + n.x * .3f;
          bar({X, b, BR_Z + z0}, {X, b, BR_Z + z1}, n, .7f);
          bar({X, a, BR_Z + z0}, {X, b, BR_Z + z1}, n, .5f);
          bar(vec3{X, a, BR_Z + z1} + n * .006f, vec3{X, b, BR_Z + z0} + n * .006f, n, .5f);  // braces cross in front of one another
        }
        for (float z : {z0, z1}) {
          vec3 n{0, 0, z == z1 ? s : -s};
          float Z = BR_Z + z;
          bar({tx - HX, b, Z}, {tx + HX, b, Z}, n, .7f);
          m.st = dk;
          bar({tx - HX, a, Z}, {tx + HX, b, Z}, n, .5f);
          bar(vec3{tx + HX, a, Z} + n * .006f, vec3{tx - HX, b, Z} + n * .006f, n, .5f);
          m.st = st;
        }
        if (fine && (i % 2)) {
          m.st = dk;
          m.bbox({tx - HX, b - .12f, BR_Z + std::min(z0, z1)}, {tx + HX, b, BR_Z + std::max(z0, z1)});
        }  // inspection floors
      }
      m.st = st;
      m.bbox({tx - HX - 1, TOWER_TOP - 2, BR_Z + std::min(z0, z1) - .8f}, {tx + HX + 1, TOWER_TOP, BR_Z + std::max(z0, z1) + .8f});
      m.st = dk;
      m.bbox({tx - 2.6f, TOWER_TOP, BR_Z + cz - 1.5f}, {tx + 2.6f, TOWER_TOP + 1.5f, BR_Z + cz + 1.5f});  // cable saddle
      if (fine) {
        m.st = st;
        for (float x : {-HX - .9f, HX + .9f})
          for (float y : {.55f, 1.05f}) strut(m, {tx + x, TOWER_TOP + y, BR_Z + s * (zi - .7f)}, {tx + x, TOWER_TOP + y, BR_Z + s * (zo + .7f)}, .07f, .07f);
        for (float y : {.55f, 1.05f})
          strut(m, {tx - HX - .9f, TOWER_TOP + y, BR_Z + s * (zo + .7f)}, {tx + HX + .9f, TOWER_TOP + y, BR_Z + s * (zo + .7f)}, .07f, .07f);
      }
    }
    // arches between the legs: one high over the road, one under it
    auto arch = [&](float spring, float crown, float top, int n) {
      for (float x : {-HX, HX}) {
        vec3 nn{x > 0 ? 1.f : -1.f, 0, 0};
        float X = tx + x + nn.x * .2f;
        auto P = [&](int k, bool up) {
          float z = lerp(-zi, zi, (float)k / n), q = z / zi, y = up ? top : lerp(spring, crown, sqrtf(std::max(0.f, 1 - q * q)));
          return vec3{X, y, BR_Z + z};
        };
        m.st = st;
        bar(P(0, true), P(n, true), nn, 1.0f, .5f);
        for (int k = 0; k < n; k++) {
          m.st = st;
          bar(P(k, false), P(k + 1, false), nn, 1.05f, .5f);
          if (k) bar(P(k, false), P(k, true), nn, .42f);
          m.st = dk;
          bar(P(k, false), P(k + 1, true), nn, .34f);
          bar(P(k + 1, false), P(k, true), nn, .34f);
          if (fine && x > 0) {
            vec3 o{-2 * X + 2 * tx, 0, 0};
            m.st = dk;
            if (k % 2 == 0) {
              bar(P(k, false), P(k, false) + o, {0, 1, 0}, .4f);
              bar(P(k, true), P(k, true) + o, {0, 1, 0}, .4f);
            }
          }
        }
      }
    };
    arch(66, 95, 106, 10);
    arch(9, dkY - 12, dkY - 7.2f, 10);
    m.st = st;
    for (float x : {-HX, HX}) m.bbox({tx + x - .5f, TOWER_TOP - 3.4f, BR_Z - zi}, {tx + x + .5f, TOWER_TOP - 2, BR_Z + zi});
    if (fine) {
      m.st = dk;
      m.bbox({tx - 1.6f, TOWER_TOP - .3f, BR_Z - zi}, {tx + 1.6f, TOWER_TOP, BR_Z + zi});
      m.st = st;
      for (float x : {-1.55f, 1.55f})
        for (float y : {.5f, 1.0f}) strut(m, {tx + x, TOWER_TOP + y, BR_Z - zi + .6f}, {tx + x, TOWER_TOP + y, BR_Z + zi - .6f}, .06f, .06f);
    }
    if (!fine) return;
    m.st = S(0xffffff, M_SIGN, .8f);
    for (float n : {-1.f, 1.f})
      if (tx == BR_TOWER_E) decal(m, {tx + n * 1.2f, 71, BR_Z + n * 5.1f}, {0, 0, -10.2f * n}, {0, 19, 0}, tStars);
    for (float s : {-1.f, 1.f}) {
      float a = BR_Z + s * zi, b = BR_Z + s * zo;
      solidBox({tx - HX - .6f, RIVERBED, std::min(a, b)}, {tx + HX + .6f, TOWER_TOP, std::max(a, b)}, SF_METAL);
      solidBox({tx - 9, RIVERBED, BR_Z + s * 11 - (s < 0 ? 11.f : 0.f)}, {tx + 9, 4, BR_Z + s * 11 + (s > 0 ? 11.f : 0.f)}, SF_CONCRETE);
      solidBox({tx - 2.6f, TOWER_TOP, BR_Z + s * (zi + zo) * .5f - 1.5f}, {tx + 2.6f, TOWER_TOP + 1.5f, BR_Z + s * (zi + zo) * .5f + 1.5f}, SF_METAL, true);
    }
    solidBox({tx - 1.6f, TOWER_TOP - 3, BR_Z - zi}, {tx + 1.6f, TOWER_TOP, BR_Z + zi}, SF_METAL, true);
    for (float s : {-1.f, 1.f})
      rail({{tx + s * 1.55f, TOWER_TOP + 1.03f, BR_Z - zi + .6f}, {tx + s * 1.55f, TOWER_TOP + 1.03f, BR_Z + zi - .6f}}, SF_METAL, "Tower Top");
    ladder({tx + 9, RIVERBED, BR_Z - 6}, 0, 4 - RIVERBED);
  }
  // Rungs on a wall that a swimmer can climb: a flight of shallow solids. p at the foot, yaw points away from the wall, h: height.
  void ladder(vec3 p, float yaw, float h) {
    MB m = mb();
    m.X = mAt({p.x, 0, p.z}, yaw);
    m.st = S(0xc8a21c, M_METAL, .5f);
    float y1 = p.y + h, y0 = WATER_Y - 1.4f;
    for (float s : {-.3f, .3f}) {
      m.cyl({.18f, y0, s}, {.18f, y1 + .95f, s}, .035f, .035f, 6, false);
      m.cyl({.18f, y1 + .95f, s}, {-.5f, y1 + .95f, s}, .035f, .035f, 6, false);
      m.cyl({-.5f, y1 + .95f, s}, {-.5f, y1, s}, .035f, .035f, 6, false);
    }
    for (float y = y0 + .2f; y < y1; y += .33f) m.cyl({.18f, y, -.3f}, {.18f, y, .3f}, .02f, .02f, 5, false);
    int n = std::max(3, (int)ceilf((y1 - WATER_Y + .9f) / .34f));
    for (int i = 0; i < n; i++) {
      float t = lerp(WATER_Y - .55f, y1, (i + 1.f) / n), d = .24f * (n - i);
      solid(SOL_BOX, vec3{p.x, 0, p.z} + yawDir(yaw) * (d * .5f), {d * .5f, 0, .55f}, yaw, t - .4f, t, t, SF_METAL, true);
    }
  }
  void roadSignBoard(vec3 a, vec3 r, float h, vec4 uv, float depth = .10f) {
    MB m = mb();
    vec3 u{0, h, 0}, n = norm(cross(r, u));
    m.st = S(0x9aa2a4, M_METAL, .5f, 0, .5f);
    vec3 b = a - n * depth;
    m.quad(b + r, b, b + u, b + r + u);
    m.quad(b, a, a + u, b + u);
    m.quad(a + r, b + r, b + r + u, a + r + u);
    m.quad(a + u, a + r + u, b + r + u, b + u);
    m.quad(b, b + r, a + r, a);
    decal(m, a, r, u, uv, .04f);
    m.st.param = 1;
  }
  // Truss across the road carrying signs. x0, z0..z1: feet; y: road level; face -1 reads for traffic heading west (east side of the truss), +1 for traffic
  // heading east.
  void gantry(float x, float y, float z0, float z1, const std::vector<std::pair<vec2, vec4>> &west, const std::vector<std::pair<vec2, vec4>> &east) {
    MB m = mb();
    m.st = S(0x8f999c, M_METAL, .5f, 0, .4f);
    const float h = 6.0f, H = 1.5f;
    for (float z : {z0, z1}) {
      for (float q : {-.55f, .55f}) m.cyl({x + q, y - .2f, z}, {x + q, y + h + H, z}, .13f, .11f, 8, false);
      for (int k = 0; k < 5; k++) strut(m, {x - .55f, y + .3f + k * 1.2f, z}, {x + .55f, y + 1.4f + k * 1.2f, z}, .05f, .05f);
      solid(SOL_BOX, {x, 0, z}, {.7f, 0, .16f}, 0, y - .2f, y + h + H, y + h + H, SF_METAL, true);
    }
    int n = std::max(4, (int)((z1 - z0) / 1.6f));
    for (float q : {-.55f, .55f})
      for (float v : {h, h + H}) m.cyl({x + q, y + v, z0}, {x + q, y + v, z1}, .075f, .075f, 6, false);
    for (int k = 0; k < n; k++) {
      float a = lerp(z0, z1, (float)k / n), b = lerp(z0, z1, (k + 1.f) / n);
      for (float q : {-.55f, .55f}) strut(m, {x + q, y + (k & 1 ? h : h + H), a}, {x + q, y + (k & 1 ? h + H : h), b}, .05f, .05f);
      strut(m, {x - .55f, y + h, a}, {x + .55f, y + h, b}, .05f, .05f);
      strut(m, {x - .55f, y + h + H, b}, {x + .55f, y + h + H, a}, .05f, .05f);
    }
    solidBox({x - .6f, y + h, z0}, {x + .6f, y + h + H, z1}, SF_METAL, true);
    for (int f = 0; f < 2; f++)
      for (auto &b : f ? east : west) {
        float w = b.first.y, c = b.first.x, hh = w * fabsf((b.second.w - b.second.y) / (b.second.z - b.second.x));
        if (f)
          roadSignBoard({x - .72f, y + h - .5f, c - w * .5f}, {0, 0, w}, hh, b.second);
        else
          roadSignBoard({x + .72f, y + h - .5f, c + w * .5f}, {0, 0, -w}, hh, b.second);
        m.st = S(0xfff0d0, M_GLOW, .5f, .2f);
        m.box({x + (f ? -1.5f : 1.5f), y + h - .7f, c}, {.12f, .05f, w * .35f});
        m.st = S(0x8f999c, M_METAL, .5f, 0, .4f);
      }
  }
  void bridgeNear(float x0, float x1) {
    Way w = deckWay(x0, x1);
    size_t n = w.p.size() - 1;
    const Finish conc = S(0xb9b2a4, M_STONE, .85f, 0, 1), cap = S(0xc6c0b2, M_STONE, .8f, 0, 1), st = S(STEEL, M_METAL, .5f), dk = S(STEEL2, M_METAL, .55f),
                 road = S(0x3a3a3c, M_ASPHALT, .9f);
    MB m = mb();
    ribbon(w, 0, n, -BR_HW, BR_HW, .004f, road);
    wall(w, 0, n, 0, .26f, 0, .34f, conc, cap);
    wall(w, 0, n, 0, .16f, .3f, .84f, conc, cap);
    for (size_t i = 0; i < n; i++) {
      vec3 a = w.p[i], b = w.p[i + 1];
      float xm = (a.x + b.x) * .5f;
      bool ground_ = xm > -196;
      slope(a, b, BR_OUT, ground_ ? 60.f : 1.5f, 0, SF_ASPHALT);
      slope(a, b, .14f, 0, .84f, SF_CONCRETE, true);
      m.st = dk;
      m.quad(a + vec3{0, -1.1f, -BR_OUT}, b + vec3{0, -1.1f, -BR_OUT}, b + vec3{0, -1.1f, BR_OUT}, a + vec3{0, -1.1f, BR_OUT});
      for (float s : {-1.f, 1.f}) {  // travelling west, the north side is on the right: offset o = -s * z
        bool open = mouth(s, xm), plat = fabsf(xm - CAB_E) < 3 || fabsf(xm - CAB_W) < 3;
        float o = -s;
        if (open) {
          ribbon(w, i, i + 1, std::min(o * BR_HW, o * BR_OUT), std::max(o * BR_HW, o * BR_OUT), .004f, road);
          continue;
        }
        if (a.x < -103) {  // kerb wall, walkway, railing
          if (merge(s, xm))
            ribbon(w, i, i + 1, std::min(o * BR_HW, o * BR_OUT), std::max(o * BR_HW, o * BR_OUT), .004f, road);
          else {
            wall(w, i, i + 1, o * 10.15f, .30f, 0, .30f, conc, cap);
            wall(w, i, i + 1, o * 10.15f, .16f, .30f, .86f, conc, cap);
            if (a.x < -116) slope(a + vec3{0, 0, s * 10.15f}, b + vec3{0, 0, s * 10.15f}, .13f, 0, .86f, SF_CONCRETE, true);
            ribbon(w, i, i + 1, std::min(o * 10.3f, o * BR_OUT), std::max(o * 10.3f, o * BR_OUT), .17f, S(0xb0a898, M_SIDEWALK, .9f));
            slope(a + vec3{0, 0, s * 11.55f}, b + vec3{0, 0, s * 11.55f}, 1.25f, 0, .17f, SF_CONCRETE);
          }
          if (!plat) {
            vec3 p = a + vec3{0, .17f, s * 12.62f}, q = b + vec3{0, .17f, s * 12.62f};
            int k = std::max(1, (int)roundf(len(b - a) / 2.5f));
            m.st = st;
            strut(m, p + vec3{0, 1.08f, 0}, q + vec3{0, 1.08f, 0}, .11f, .08f);
            for (float y : {.16f, .62f}) strut(m, p + vec3{0, y, 0}, q + vec3{0, y, 0}, .05f, .06f);
            for (int j = 0; j < k; j++) {
              vec3 c = lerp(p, q, (float)j / k), d = lerp(p, q, (j + 1.f) / k);
              m.box(c + vec3{0, .56f, 0}, {.05f, .56f, .05f}, 12);
              vec3 u{0, .16f, 0}, v{0, 1.04f, 0};
              strut(m, c + u, d + v, .03f, .04f);
              strut(m, c + v, d + u, .03f, .04f);
            }
            slope(p, q, .06f, .1f, 1.12f, SF_METAL, true);
          } else {
            for (float e : {-1.f, 1.f}) {
              vec3 c = (a + b) * .5f + vec3{e * 3, 0, 0};
              if (e > 0 ? i == 0 || fabsf(w.p[i].x - c.x) > .3f : fabsf(w.p[i + 1].x - c.x) > .3f) continue;
            }
          }
        }
        m.st = st;
        vec3 f{0, 0, s * BR_OUT};
        if (s < 0)
          m.quad(b + f + vec3{0, -1.5f, 0}, a + f + vec3{0, -1.5f, 0}, a + f + vec3{0, .18f, 0}, b + f + vec3{0, .18f, 0});
        else
          m.quad(a + f + vec3{0, -1.5f, 0}, b + f + vec3{0, -1.5f, 0}, b + f + vec3{0, .18f, 0}, a + f + vec3{0, .18f, 0});
      }
    }
    // grindable edges, one run per tile and side, broken where the ramps join
    auto run = [&](float s, float z, float up, const char *name, float xs) {
      std::vector<vec3> p;
      for (size_t i = 0; i <= n; i++) {
        float xm = i < n ? (w.p[i].x + w.p[i + 1].x) * .5f : 0;
        bool cut = z > 1 && i < n && (mouth(s, xm) || (z < 12 && merge(s, xm)));
        if (w.p[i].x < xs) p.push_back(w.p[i] + vec3{0, up, s * z});
        if ((cut || i == n) && p.size() > 1) rail(p, z > 12 ? SF_METAL : SF_CONCRETE, name);
        if (cut) p.clear();
      }
    };
    run(1, 0, .84f, "Median", -90);
    for (float s : {-1.f, 1.f}) {
      run(s, 10.15f, .86f, "Bridge Barrier", -116);
      run(s, 12.62f, 1.29f, "Bridge Railing", -104);
    }
    // paint
    float L = w.len_;
    for (float s : {-1.f, 1.f}) {
      stripe(w, 0, L, s * .52f, .12f, 0xd8a81c);
      stripe(w, 0, L, s * 9.72f, .12f, 0xe8e4d8);
      for (float q : {3.62f, 6.75f}) stripe(w, fmodf(12 - fmodf(-98 - x1, 12), 12), L, s * q, .11f, 0xe8e4d8, 3, 9);
    }
    // finger joints
    auto joint = [&](float x) {
      if (x < x0 + .3f || x > x1 - .3f) return;
      float y = bridgeY(x) + .012f;
      m.st = S(0x55595a, M_METAL, .4f, 0, .8f);
      m.quad({x - .34f, y, BR_Z + BR_HW}, {x + .34f, y, BR_Z + BR_HW}, {x + .34f, y, BR_Z - BR_HW}, {x - .34f, y, BR_Z - BR_HW});
      m.st = S(0x17181a, M_PLAIN, .9f);
      for (float z = -BR_HW + .1f; z < BR_HW; z += .42f)
        m.quad({x - .16f, y + .005f, BR_Z + z + .07f}, {x + .16f, y + .005f, BR_Z + z + .07f}, {x + .16f, y + .005f, BR_Z + z},
               {x - .16f, y + .005f, BR_Z + z});
    };
    for (float x : {-200.f, -360.f, BR_X1, BR_TOWER_E, -700.f, -870.f, -1040.f, BR_TOWER_W, -1260.f, BR_X2 + 1.5f}) joint(x);
    // lamps on both kerbs, staggered
    for (int k = 0; k < 40; k++) {
      float x = -128 - k * 34.f;
      if (x < x0 || x >= x1) continue;
      float s = k & 1 ? 1.f : -1.f;
      if (mouth(s, x) || mouth(s, x - 3) || mouth(s, x + 3) || merge(s, x)) continue;
      prop(PR_LAMP, {x, bridgeY(x) + .03f, BR_Z + s * 10.55f}, s > 0 ? -PI / 2 : PI / 2);
    }
    for (float tx : {BR_TOWER_E, BR_TOWER_W})
      if (tx >= x0 && tx < x1) tower(tx, true);
    under(x0, x1, true);
    cables(x0, x1, true);
    anchorages(x0, x1, true);
    auto on = [&](float x) { return x >= x0 && x < x1; };
    float g = 11.0f;
    if (on(-300)) gantry(-300, bridgeY(-300), BR_Z - g, BR_Z + g, {{{BR_Z - 5.2f, 8.2f}, tGreen[0]}}, {{{BR_Z + 5.2f, 8.2f}, tGreen[1]}});
    if (on(-640)) gantry(-640, bridgeY(-640), BR_Z - g, BR_Z + g, {{{BR_Z - 5.2f, 8.2f}, tGreen[2]}}, {{{BR_Z + 5.2f, 8.2f}, tGreen[3]}});
    if (on(-1000)) gantry(-1000, bridgeY(-1000), BR_Z - g, BR_Z + g, {{{BR_Z - 5.2f, 8.2f}, tGreen[4]}}, {{{BR_Z + 5.2f, 8.2f}, tGreen[5]}});
    if (on(-1330)) gantry(-1330, bridgeY(-1330), BR_Z - g, BR_Z + g, {{{BR_Z - 5.2f, 8.2f}, tGreen[6]}}, {{{BR_Z + 5.2f, 8.2f}, tGreen[7]}});
    if (on(-872))
      for (float s : {-1.f, 1.f}) {
        float y = bridgeY(-872) + 1.5f;
        vec3 a{-872 - s * .02f, y, BR_Z + s * 13.0f};
        m.st = st;
        strut(m, {-872, y - 1.4f, a.z}, {-872, y + 1.2f, a.z}, .1f, .1f);
        roadSignBoard({-872 + s * .06f, y, a.z + 1.1f * s}, {0, 0, -2.2f * s}, .75f, tLine[s > 0 ? 1 : 0], .06f);
      }
  }
  // Steel below the road, and what holds up the approach.
  void under(float x0, float x1, bool fine) {
    MB m = mb();
    Finish st = S(STEEL, M_METAL, .5f), dk = S(STEEL2, M_METAL, .55f);
    const float P = 10;
    auto bar = [&](vec3 a, vec3 b, float w, float h) {
      if (fine)
        strut(m, a, b, w, h);
      else
        strip(m, a, b, {0, 0, b.z > BR_Z ? 1.f : -1.f}, h);
    };
    for (float x = x1; x > x0 + .1f; x -= P) {
      float a = std::max(x0, x - P), D = trussDepth((a + x) * .5f), ya = bridgeY(a), yb = bridgeY(x);
      if (x > BR_X1 + .5f) {  // plate girders
        if (x > -190) continue;
        m.st = dk;
        for (float z : {-9.2f, -3.2f, 3.2f, 9.2f})
          if (fine || fabsf(z) > 5) bar({a, ya - 2.0f, BR_Z + z}, {x, yb - 2.0f, BR_Z + z}, .5f, 1.8f);
        if (fine) strut(m, {a, ya - 1.6f, BR_Z - 12.4f}, {a, ya - 1.6f, BR_Z + 12.4f}, .3f, .8f);
        continue;
      }
      for (float s : {-1.f, 1.f}) {
        float z = BR_Z + s * 12.35f;
        m.st = st;
        if (fine) {
          slope({a, ya - 1.3f, z}, {x, yb - 1.3f, z}, .21f, .31f, .29f, SF_METAL, true);
          slope({a, ya - 1.2f - D, z}, {x, yb - 1.2f - D, z}, .24f, .31f, .29f, SF_METAL, true);
        }
        bar({a, ya - 1.3f, z}, {x, yb - 1.3f, z}, .45f, .6f);
        bar({a, ya - 1.2f - D, z}, {x, yb - 1.2f - D, z}, .5f, .6f);
        m.st = dk;
        bar({a, ya - 1.3f, z}, {a, ya - 1.2f - D, z}, .28f, .34f);
        bar({a, ya - 1.3f, z}, {x, yb - 1.2f - D, z}, .26f, .32f);
        bar({a, ya - 1.2f - D, z}, {x, yb - 1.3f, z}, .26f, .32f);
      }
      if (fine) {
        m.st = dk;
        strut(m, {a, ya - 1.65f, BR_Z - 14.2f}, {a, ya - 1.65f, BR_Z + 14.2f}, .4f, .9f);
        strut(m, {a, ya - 1.2f - D, BR_Z - 12.35f}, {a, ya - 1.2f - D, BR_Z + 12.35f}, .3f, .4f);
        strut(m, {a, ya - 1.2f - D, BR_Z - 12.35f}, {x, yb - 1.2f - D, BR_Z + 12.35f}, .22f, .22f);
        strut(m, {a, ya - 1.2f - D, BR_Z + 12.35f}, {x, yb - 1.2f - D, BR_Z - 12.35f}, .22f, .22f);
        strut(m, {a, ya - 2, BR_Z}, {a, ya - 1.2f - D, BR_Z - 12}, .18f, .2f);
        strut(m, {a, ya - 2, BR_Z}, {a, ya - 1.2f - D, BR_Z + 12}, .18f, .2f);
        for (float z : {-6.f, 0.f, 6.f}) strut(m, {a, ya - 1.45f, BR_Z + z}, {x, yb - 1.45f, BR_Z + z}, .22f, .55f);
      }
    }
    // stone ramp off 10th Avenue
    if (x1 > -196) {
      Way w = deckWay(std::max(x0, -196.f), x1);
      size_t n = w.p.size() - 1;
      for (size_t i = 0; i < n; i++)
        for (float s : {-1.f, 1.f}) {
          vec3 a = w.p[i], b = w.p[i + 1], f{0, 0, s * (BR_OUT - .06f)};
          m.st = S(0xa49a88, M_STONE, .9f, 0, .6f);
          vec3 A = a + f, B = b + f, A0{A.x, 0, A.z}, B0{B.x, 0, B.z};
          if (s < 0)
            m.quad(B0, A0, A, B);
          else
            m.quad(A0, B0, B, A);
          if (fine && a.y > 2.2f && i % 2 == 0) {
            m.st = S(0xb8ae9a, M_STONE, .85f, 0, 1);
            m.bbox({a.x - .5f, 0, A.z - (s < 0 ? .16f : 0.f)}, {a.x + .5f, a.y - .4f, A.z + (s > 0 ? .16f : 0.f)});
          }
        }
      if (x0 <= -196) {
        float y = bridgeY(-196) - 1;
        m.st = S(0xa49a88, M_STONE, .9f, 0, .6f);
        m.quad({-196, 0, BR_Z - 12.7f}, {-196, 0, BR_Z + 12.7f}, {-196, y, BR_Z + 12.7f}, {-196, y, BR_Z - 12.7f});
        if (fine) {
          m.st = S(0x2c3236, M_METAL, .6f);
          m.box({-196.04f, 1.1f, BR_Z + 5}, {.05f, 1.1f, .6f});
          sign({-196.08f, 1.2f, BR_Z - 4}, {0, 0, 5}, {0, 2.1f, 0}, tTags[2]);
        }
      }
    }
    // steel bents with arched knees
    for (float x : {-222.f, -248.f, -280.f, -304.f, -328.f, -352.f, -376.f, -400.f, -424.f})
      if (x >= x0 && x < x1) {
        float y = bridgeY(x) - 2.9f;
        m.st = st;
        strut(m, {x, y + .1f, BR_Z - 11.2f}, {x, y + .1f, BR_Z + 11.2f}, 1.0f, 1.3f, true);
        for (float s : {-1.f, 1.f}) {
          float z = BR_Z + s * 10.4f;
          m.st = st;
          m.bbox({x - .55f, 0, z - .55f}, {x + .55f, y, z + .55f}, 12);
          m.st = S(0xa49a88, M_STONE, .9f, 0, .6f);
          m.bbox({x - .85f, 0, z - .85f}, {x + .85f, 1.3f, z + .85f}, 4);
          if (fine) {
            solidBox({x - .8f, 0, z - .8f}, {x + .8f, y, z + .8f}, SF_METAL);
            m.st = dk;
            vec3 p{x, y - 6.0f, z - s * .5f};
            for (int k = 1; k <= 7; k++) {
              float t = PI * .5f * k / 7;
              vec3 q{x, y - 6.0f + 5.5f * sinf(t), z - s * (.5f + 7.5f * (1 - cosf(t)))};
              strut(m, p, q, .5f, .4f);
              p = q;
            }
            for (float h = 3.2f; h < y - 1; h += 2.6f) m.box({x, h, z}, {.62f, .07f, .62f});
          }
        }
        if (fine) {
          m.st = dk;
          strut(m, {x, y - 1.2f, BR_Z}, {x, y, BR_Z}, .3f, .3f);
          prop(PR_LAMP, {x + 8, CURB, BR_Z + 9.7f}, -PI / 2);
        }
      }
  }
  void cables(float x0, float x1, bool fine) {
    float a = std::max(x0, CAB_W), b = std::min(x1, CAB_E);
    if (a >= b) return;
    MB m = mb();
    Finish ca = S(0x8c9698, M_METAL, .5f), band = S(STEEL2, M_METAL, .5f), rope = S(0x9aa4a6, M_METAL, .5f);
    auto P = [&](float x, float s, float o, float up = 0) { return vec3{x, cableY(x) + up, BR_Z + s * (cableZ(x) + o)}; };
    std::vector<float> xs;
    for (float x = b; x > a + .1f; x -= fine ? 5.f : 12.5f) xs.push_back(x);
    xs.push_back(a);
    for (float t : {BR_TOWER_E, BR_TOWER_W})
      if (t < b - .1f && t > a + .1f) xs.push_back(t);
    std::sort(xs.rbegin(), xs.rend());
    xs.erase(std::unique(xs.begin(), xs.end(), [](float p, float q) { return fabsf(p - q) < .2f; }), xs.end());
    for (float s : {-1.f, 1.f}) {
      for (size_t i = 0; i + 1 < xs.size(); i++) {
        m.st = ca;
        if (!fine) {
          m.cyl(P(xs[i], s, 0), P(xs[i + 1], s, 0), .85f, .85f, 5, false);
          continue;
        }
        for (float o : {-CAB_GAP, CAB_GAP}) m.cyl(P(xs[i], s, o), P(xs[i + 1], s, o), CAB_R, CAB_R, 10, false);
        m.st = S(0x6c7678, M_METAL, .6f, 0, .5f);
        vec3 p = P(xs[i], s, 0, .36f), q = P(xs[i + 1], s, 0, .36f);
        strut(m, p, q, 1.1f, .05f);
        slope(p, q, CAB_GAP + .2f, .7f, .03f, SF_METAL, true, .05f);
        m.st = rope;
        for (float o : {-1.1f, 1.1f}) {
          strut(m, P(xs[i], s, o, 1.45f), P(xs[i + 1], s, o, 1.45f), .03f, .03f);
          m.box(P(xs[i], s, o, .85f), {.025f, .6f, .025f}, 12);
        }
      }
      for (float o : {-CAB_GAP, CAB_GAP})
        if (fine) {
          std::vector<vec3> p;
          for (float x : xs) p.push_back(P(x, s, o, CAB_R + .02f));
          rail(p, SF_METAL, "Main Cable");
        }
      for (float x = BR_X1; x > CAB_W; x -= 10) {
        if (x >= b || x < a || fabsf(x - BR_TOWER_E) < 6 || fabsf(x - BR_TOWER_W) < 6) continue;
        float yd = bridgeY(x) - 1.3f, yc = cableY(x);
        if (yc < yd + 2.2f || mouth(s, x)) continue;
        float zd = BR_Z + s * std::min(cableZ(x), 14.1f);
        m.st = rope;
        if (!fine) {
          strip(m, {x, yd, zd}, {x, yc, BR_Z + s * cableZ(x)}, {0, 0, s}, .22f);
          continue;
        }
        // A thin target for the paired suspenders, separate from the main cable.
        solidBox({x - .38f, yd, zd - .35f}, {x + .38f, yc - 1.6f, zd + .35f}, SF_METAL, true);
        for (float o : {-.32f, .32f})
          for (float c : {-CAB_GAP, CAB_GAP})
            if (c * o > 0) strut(m, {x + o, yd, zd + s * c * .4f}, {x + o, yc, BR_Z + s * (cableZ(x) + c)}, .075f, .075f);
        m.st = band;
        for (float c : {-CAB_GAP, CAB_GAP}) {
          vec3 q = P(x, s, c), d = norm(P(x + .5f, s, c) - P(x - .5f, s, c));
          m.cyl(q - d * .45f, q + d * .45f, CAB_R + .07f, CAB_R + .07f, 10);
        }
      }
    }
  }
  // Masonry that takes the pull of the cables: a pierced block on the Manhattan shore, a bunker in the Palisades.
  void anchorages(float x0, float x1, bool fine) {
    MB m = mb();
    Finish st = S(0xb0a690, M_STONE, .9f, 0, .7f), tr = S(0xc2b8a2, M_STONE, .85f, 0, 1);
    const float E0 = -477, E1 = -454.5f;
    if (E1 >= x0 && E1 < x1) {
      float top = bridgeY(-466) - 1.4f, z0 = BR_Z - 17.5f, z1 = BR_Z + 17.5f, a = -471.2f, b = -461.8f, sp = 4.4f, cr = 8.6f;
      m.st = st;
      m.bbox({E0, -4, z0}, {a, top - .01f, z1}, 4);
      m.bbox({b, -4, z0}, {E1, top - .01f, z1}, 4);
      m.st = tr;
      m.bbox({E0 - .35f, top - 1.6f, z0 - .35f}, {E1 + .35f, top, z1 + .35f});
      m.bbox({E0 - .3f, 0, z0 - .3f}, {a, 1.4f, z1 + .3f}, 2);
      m.bbox({b, 0, z0 - .3f}, {E1 + .3f, 1.4f, z1 + .3f}, 1);
      const int N = fine ? 12 : 5;
      auto A = [&](int i) {
        float t = PI * i / N;
        return vec2{(a + b) * .5f - (b - a) * .5f * cosf(t), sp + (cr - sp) * sinf(t)};
      };
      for (int i = 0; i < N; i++) {
        vec2 p = A(i), q = A(i + 1);
        m.st = st;
        for (float z : {z0, z1}) m.quadFacing({p.x, p.y, z}, {q.x, q.y, z}, {q.x, top, z}, {p.x, top, z}, {0, 0, z == z0 ? -1.f : 1.f});
        m.quadFacing({p.x, p.y, z1}, {q.x, q.y, z1}, {q.x, q.y, z0}, {p.x, p.y, z0}, {0, -1, 0});
        if (fine) {
          m.st = tr;
          for (float z : {z0 - .12f, z1 + .12f}) {
            vec2 c{(a + b) * .5f, sp};
            vec2 u = p + norm(p - c) * .8f, v = q + norm(q - c) * .8f;
            m.quad({p.x, p.y, z}, {q.x, q.y, z}, {v.x, v.y, z}, {u.x, u.y, z});
          }
        }
      }
      for (float s : {-1.f, 1.f}) {
        float zc = BR_Z + s * 14.8f;
        m.st = tr;
        m.bbox({E0 + 6, top, zc - 2.6f}, {E1, top + 3.4f, zc + 2.6f});
        m.bbox({CAB_E + .5f, top, zc - 2.0f}, {E1 - .6f, top + 5.4f, zc + 2.0f});
        if (fine) solidBox({CAB_E + .5f, top, zc - 2.0f}, {E1 - .6f, top + 5.4f, zc + 2.0f}, SF_CONCRETE);
      }
      if (!fine) return;
      for (float s : {-1.f, 1.f}) {
        float y = bridgeY(CAB_E);
        m.st = tr;
        m.bbox({CAB_E - 3, y - 1.2f, BR_Z + s * 14.3f - 1.6f}, {CAB_E + 3, y + .17f, BR_Z + s * 14.3f + 1.6f});
        solidBox({CAB_E - 3, y - 1.2f, BR_Z + s * 14.3f - 1.6f}, {CAB_E + 3, y + .17f, BR_Z + s * 14.3f + 1.6f}, SF_CONCRETE);
      }
      solidBox({E0, -9, z0}, {a, top, z1}, SF_CONCRETE);
      solidBox({b, -9, z0}, {E1, top, z1}, SF_CONCRETE);
      solidBox({a, cr - .6f, z0}, {b, top, z1}, SF_CONCRETE);
      m.st = S(0xffe0a8, M_GLOW, .5f, .3f);
      for (float z = z0 + 5; z < z1; z += 8) m.box({(a + b) * .5f, cr - .2f, z}, {.5f, .06f, .12f});
      for (float s : {-1.f, 1.f})
        if (s > 0) sign({E1 + .34f, 14, BR_Z + 7.5f}, {0, 0, -15}, {0, 2.6f, 0}, tLine[2]);
    }
    if (CAB_W - 8 >= x0 && CAB_W - 8 < x1)
      for (float s : {-1.f, 1.f}) {
        float y = bridgeY(CAB_W), zc = BR_Z + s * 15.2f;
        m.st = st;
        m.bbox({CAB_W - 20, 2, zc - 2.4f}, {CAB_W - .5f, y + 3.6f, zc + 3.2f});
        m.st = tr;
        m.bbox({CAB_W - 20.3f, y + 3.6f, zc - 2.7f}, {CAB_W - .2f, y + 4.1f, zc + 3.5f});
        m.bbox({CAB_W - 3, y - 1.2f, BR_Z + s * 14.3f - 1.6f}, {CAB_W + 3, y + .17f, BR_Z + s * 14.3f + 1.6f});
        if (fine) {
          solidBox({CAB_W - 20, 2, zc - 2.4f}, {CAB_W - .5f, y + 4.1f, zc + 3.2f}, SF_CONCRETE);
          solidBox({CAB_W - 3, y - 1.2f, BR_Z + s * 14.3f - 1.6f}, {CAB_W + 3, y + .17f, BR_Z + s * 14.3f + 1.6f}, SF_CONCRETE);
        }
      }
    if (BR_X2 >= x0 && BR_X2 < x1) {
      m.st = st;
      m.bbox({BR_X2 - 3, 10, BR_Z - BR_OUT - 1}, {BR_X2 + 3.5f, bridgeY(BR_X2 + 3) - 1.2f, BR_Z + BR_OUT + 1});
      if (fine) solidBox({BR_X2 - 3, 2, BR_Z - BR_OUT - 1}, {BR_X2 + 3.5f, NJ_Y - 1.2f, BR_Z + BR_OUT + 1}, SF_CONCRETE);
    }
    for (float x : {-1290.f + 26, -1330.f})
      if (x >= x0 && x < x1) {
        float y = bridgeY(x) - 6.9f, g = x > NJ_SHORE ? RIVERBED : terrainY(x, BR_Z) - 1;
        for (float s : {-1.f, 1.f}) {
          m.st = tr;
          m.bbox({x - 2, g, BR_Z + s * 11 - 2}, {x + 2, y, BR_Z + s * 11 + 2}, 12);
          if (fine) solidBox({x - 2, g, BR_Z + s * 11 - 2}, {x + 2, y, BR_Z + s * 11 + 2}, SF_CONCRETE);
        }
        m.st = tr;
        m.bbox({x - 2.3f, y - 2.2f, BR_Z - 13.4f}, {x + 2.3f, y, BR_Z + 13.4f});
      }
  }
  void bridgeFar(float x0, float x1) {
    Way w = deckWay(x0, x1);
    size_t n = w.p.size() - 1;
    MB m = mb();
    ribbon(w, 0, n, -BR_HW, BR_HW, 0, S(0x3a3a3c, M_ASPHALT, .9f));
    wall(w, 0, n, 0, .26f, 0, .84f, S(0xb9b2a4, M_STONE, .85f, 0, 1), S(0xc6c0b2, M_STONE));
    for (size_t i = 0; i < n; i++) {
      vec3 a = w.p[i], b = w.p[i + 1];
      m.st = S(STEEL2, M_METAL, .55f);
      m.quad(a + vec3{0, -1.1f, -BR_OUT}, b + vec3{0, -1.1f, -BR_OUT}, b + vec3{0, -1.1f, BR_OUT}, a + vec3{0, -1.1f, BR_OUT});
      for (float s : {-1.f, 1.f}) {
        if (mouth(s, (a.x + b.x) * .5f)) continue;
        ribbon(w, i, i + 1, std::min(-s * 10.f, -s * BR_OUT), std::max(-s * 10.f, -s * BR_OUT), .17f, S(0xb0a898, M_SIDEWALK, .9f));
        vec3 f{0, 0, s * BR_OUT};
        m.st = S(STEEL, M_METAL, .5f);
        m.quad(a + f + vec3{0, -1.5f, 0}, b + f + vec3{0, -1.5f, 0}, b + f + vec3{0, .5f, 0}, a + f + vec3{0, .5f, 0});
      }
    }
    for (float tx : {BR_TOWER_E, BR_TOWER_W})
      if (tx >= x0 && tx < x1) tower(tx, false);
    under(x0, x1, false);
    cables(x0, x1, false);
    anchorages(x0, x1, false);
  }
  // ---- the interchange beside the eastern tower ----
  // Builds the parts of the three ramps whose middle lies between z0 and z1.
  void ramps(float z0, float z1, bool fine) {
    const Way wy[3] = {Way(rampUp()), Way(rampOff()), Way(rampOn())};
    const float hw[3] = {RAMP_HW, SPUR_HW, SPUR_HW};
    const Finish conc = S(0xb4ac9c, M_STONE, .85f, 0, 1), cap = S(0xc4bdae, M_STONE, .8f, 0, 1), road = S(0x3a3a3c, M_ASPHALT, .9f);
    MB m = mb();
    for (int k = 0; k < 3; k++) {
      const Way &w = wy[k];
      size_t n = w.p.size() - 1;
      std::vector<vec3> edge[2];
      auto flush = [&](int e) {
        if (edge[e].size() > 1) rail(edge[e], SF_CONCRETE, "Ramp Parapet");
        edge[e].clear();
      };
      for (size_t i = 0; i < n; i++) {
        vec3 a = w.p[i], b = w.p[i + 1], c = (a + b) * .5f;
        auto E = [&](size_t j, float o, float up = 0) {
          vec3 q = w.off(j, o, up), q0 = w.p[j];
          if (k) q.y += (bridgeY(q.x) - bridgeY(q0.x)) * (1 - smooth(BR_HW + 4, BR_HW + 16, fabsf(q0.z - BR_Z))) * (q0.y > bridgeY(q0.x) - 6 ? 1.f : 0.f);
          return q;
        };
        if (k == 0 && c.x > avX(A12) - 13) continue;
        if (c.z < z0 || c.z >= z1) {
          if (fine) {
            flush(0);
            flush(1);
          }
          continue;
        }
        float H = hw[k] + (k ? 0.f : 1.5f * smooth(RAMP_FORK.z + 30, RAMP_FORK.z + 4, a.z)),
              H2 = hw[k] + (k ? 0.f : 1.5f * smooth(RAMP_FORK.z + 30, RAMP_FORK.z + 4, b.z)), dz = fabsf(c.z - BR_Z);
        bool rim = dz < BR_OUT && c.y > bridgeY(c.x) - 3;
        if (!rim) {
          m.st = road;
          m.quad(E(i, H, .008f), E(i + 1, H2, .008f), E(i + 1, -H2, .008f), E(i, -H, .008f));
        }
        if (fine && !(rim && dz + H * .7f < BR_HW)) {
          if (k && dz < 26)
            for (float o : {-1.f, 0.f, 1.f}) slope(E(i, o * H * .667f), E(i + 1, o * H * .667f), H / 3 + .1f, 1.1f, 0, SF_ASPHALT, false, .2f);
          else
            slope(a, b, H, c.y < 3 ? 4.f : 1.1f, 0, SF_ASPHALT, false, .3f);
        }
        m.st = S(0x8c8678, M_STONE, .9f, 0, 1);
        m.quadFacing(E(i, -H * .7f, -1.5f), E(i + 1, -H2 * .7f, -1.5f), E(i + 1, H2 * .7f, -1.5f), E(i, H * .7f, -1.5f), {0, -1, 0});
        for (float s : {-1.f, 1.f})
          m.quadFacing(E(i, s * H * .7f, -1.5f), E(i + 1, s * H2 * .7f, -1.5f), E(i + 1, s * H2, -.35f), E(i, s * H, -.35f), E(i, s * H, -.35f) - E(i, 0, -.35f));
        for (int e = 0; e < 2; e++) {  // parapets, left out where another road runs through them
          float o = (e ? 1 : -1) * (H + .05f), o2 = (e ? 1 : -1) * (H2 + .05f);
          vec3 q = c + (w.s[i] + w.s[i + 1]) * (o * .5f);
          bool skip = (fabsf(q.z - BR_Z) < BR_OUT + .1f && q.y > bridgeY(q.x) - 3) || q.x > SHORE_W + 14;
          for (int j = 0; j < 3 && !skip; j++)
            if (j != k) {
              float y, d = wy[j].dist(q, &y);
              skip = d < hw[j] + (c.z < RAMP_FORK.z - 8 && dz > 40 ? 1.f : .1f) && fabsf(y - q.y) < 2.5f;
            }
          if (skip) {
            if (fine) flush(e);
            continue;
          }
          vec3 A = E(i, o), B = E(i + 1, o2);
          m.st = conc;
          Way ww({A, B});
          wall(ww, 0, 1, 0, .28f, -.4f, .82f, conc, cap);
          if (fine) {
            slope(A, B, .14f, .5f, .82f, SF_CONCRETE, true, .06f);
            if (edge[e].empty()) edge[e].push_back(A + vec3{0, .83f, 0});
            edge[e].push_back(B + vec3{0, .83f, 0});
          }
        }
        if (c.y < 3.2f && k == 0) {
          m.st = conc;
          for (float s : {-1.f, 1.f}) {
            vec3 A = w.off(i, s * H), B = w.off(i + 1, s * H);
            m.quadFacing({A.x, -6, A.z}, {B.x, -6, B.z}, B, A, A - w.off(i, 0));
          }
        }
        if ((int)((w.d[i + 1] + 10) / 24) != (int)((w.d[i] + 10) / 24)) {
          if (c.y > 3.2f && dz > 15 && dz < 400) {
            float gy = c.x > SHORE_W ? 0 : RIVERBED;
            m.st = conc;
            m.cyl({c.x, gy, c.z}, {c.x, c.y - 2.6f, c.z}, 1.0f, .9f, fine ? 14 : 6, false);
            vec3 r = norm(flat(w.s[i])) * (H * .72f);
            vec3 t{0, c.y - 2.0f, 0};
            vec3 f = flat(c);
            strut(m, f + t - r, f + t + r, 1.7f, 1.1f, true);
            m.st = S(0x8c8678, M_STONE, .9f, 0, 1);
            m.cyl({c.x, gy, c.z}, {c.x, std::max(gy + 1, WATER_Y + 1.2f), c.z}, 1.9f, 1.8f, fine ? 14 : 6);
            if (fine) solid(SOL_CYL, {c.x, 0, c.z}, {1.05f, 0, 1.05f}, 0, gy, c.y - 1.2f, c.y - 1.2f, SF_CONCRETE);
          }
        }
      }
      if (!fine) continue;
      flush(0);
      flush(1);
    }
    if (!fine) return;
    for (int k = 0; k < 3; k++) {  // paint and lamps, cut to this tile
      const Way &w = wy[k];
      for (float s = k ? 12.f : 32.f; s + 6 < w.len_; s += 6) {
        vec3 dr, c = w.at(s + 3, &dr), rt = norm(vec3{-dr.z, 0, dr.x});
        if (c.z < z0 || c.z >= z1) continue;
        auto open = [&](float q) {
          for (int j = 0; j < 3; j++)
            if (j != k && wy[j].dist(c + rt * (q * (hw[k] - .35f))) < hw[j]) return false;
          return true;
        };
        if (k == 0)
          for (float q : {-.13f, .13f}) stripe(w, s, s + 6, q, .1f, 0xd8a81c, 0, 0, .022f);
        for (float q : {-1.f, 1.f})
          if ((fabsf(c.z - BR_Z) > 20 || c.y < 24) && open(q)) stripe(w, s, s + 6, q * (hw[k] - .35f), .1f, 0xe8e4d8, 0, 0, .022f);
      }
      for (float s = 40; s < w.len_ - 20; s += 32) {
        vec3 d, c = w.at(s, &d);
        if (c.z < z0 || c.z >= z1 || c.y < 2 || fabsf(c.z - BR_Z) < 24 || fabsf(c.z - RAMP_FORK.z) < 27) continue;
        vec3 r{-d.z, 0, d.x};
        r = norm(r);
        vec3 q = c + r * (hw[k] + .05f);
        prop(PR_LAMP, {q.x, c.y + .66f, q.z}, atan2f(-r.z, -r.x));
      }
    }
    if (RAMP_FORK.z - 20 >= z0 && RAMP_FORK.z - 20 < z1) {
      vec3 c{-497.45f, RAMP_FORK.y + .5f, RAMP_FORK.z - 20};
      for (int i = 0; i < 5; i++) prop(PR_CRASHBARREL, {c.x, c.y - .5f, c.z - i * .72f});
      m.st = S(0x8f999c, M_METAL, .5f, 0, .4f);
      m.cyl({c.x, c.y, c.z - 3.6f}, {c.x, c.y + 4.4f, c.z - 3.6f}, .09f, .09f, 8, false);
      roadSignBoard({c.x - 2.1f, c.y + 2.6f, c.z - 3.5f}, {4.2f, 0, 0}, 1.8f, tGreen[8], .06f);
      solid(SOL_CYL, {c.x, 0, c.z - 3.6f}, {.1f, 0, .1f}, 0, c.y, c.y + 4.4f, c.y + 4.4f, SF_METAL, true);
    }
  }
  // ---- the Manhattan side of the river: 12th Avenue, the promenade, the piers and what is tied up at them ----
  static constexpr float PROM = -466, KERB12 = -453;
  static float bikeX(float z) { return lerp(-457.4f, -466.5f, smooth(58, 26, fabsf(z - BR_Z))); }  // the bike path swings through the arch of the anchorage
  // Timber-edged pier from the bulkhead west to x1. Solid down to the riverbed, so a swimmer meets a wall and looks for a ladder.
  void pier(float x0, float x1, float z0, float z1, bool fine, Finish top, float y = CURB, bool curb = true) {
    MB m = mb();
    m.st = top;
    const float t = y + .004f;  // the shore end laps onto the esplanade
    m.quad({x0, t, z1}, {x1, t, z1}, {x1, t, z0}, {x0, t, z0});
    m.st = S(0x6b6154, M_STONE, .9f, 0, .6f);
    m.bbox({x0, y - .9f, z0}, {x1, y - .001f, z1}, 12);
    m.st = S(0x14171a, M_PLAIN, .95f);
    m.bbox({x0 + 1.1f, RIVERBED, z0 + 1.1f}, {x1 - 1.1f, y - .9f, z1 - 1.1f}, 12);
    if (!fine) return;
    solidBox({x0, RIVERBED, z0}, {x1, y, z1}, SF_CONCRETE);
    m.st = S(0x4a3c30, M_WOOD, .9f, 0, .6f);
    for (float z : {z0 + .25f, z1 - .25f})
      for (float x = x0 + 1.5f; x < x1; x += 4.5f) m.cyl({x, RIVERBED + 4, z}, {x, y - .85f, z}, .22f, .2f, 7, false);
    for (float z = z0 + 3; z < z1; z += 4) m.cyl({x0 + .25f, RIVERBED + 4, z}, {x0 + .25f, y - .85f, z}, .22f, .2f, 7, false);
    if (curb) {
      const Finish tim = S(0x5c4a38, M_WOOD, .85f, 0, .5f);
      auto beam = [&](vec3 lo, vec3 hi) {
        MB q = mb();
        q.st = tim;
        q.bbox(lo, hi, 4);
        solidBox(lo, hi, SF_WOOD, true);
      };
      beam({x0, y, z0}, {x1 - .3f, y + .3f, z0 + .3f});
      beam({x0, y, z1 - .3f}, {x1 - .3f, y + .3f, z1});
      beam({x0, y, z0}, {x0 + .3f, y + .3f, z1});
      rail({{x1, y + .31f, z0 + .15f}, {x0 + .15f, y + .31f, z0 + .15f}, {x0 + .15f, y + .31f, z1 - .15f}, {x1, y + .31f, z1 - .15f}}, SF_WOOD, "Stringpiece");
    }
    m.st = S(0x2c2e30, M_METAL, .6f);
    for (float z : {z0 + .8f, z1 - .8f})
      for (float x = x0 + 5; x < x1 - 2; x += 16) {
        m.cyl({x, y, z}, {x, y + .5f, z}, .17f, .14f, 10, false);
        m.cyl({x, y + .5f, z}, {x, y + .62f, z}, .25f, .25f, 10);
      }
    for (float x : {x0 + 9, (x0 + x1) * .5f}) {
      ladder({x, WATER_Y, z0}, -PI / 2, y - WATER_Y);
      ladder({x + 6, WATER_Y, z1}, PI / 2, y - WATER_Y);
    }
  }
  // A pile that is all that is left of a pier.
  void stumps(float x0, float x1, float z0, float z1, int seed, bool fine) {
    Rng r(seed);
    MB m = mb();
    if (!fine) x1 = std::min(x1, x0 + 70);
    for (float x = x0; x < x1; x += 4.4f)
      for (float z = z0; z < z1; z += 3.6f) {
        if (r.chance(.24f)) continue;
        float h = r.r(-1.7f, .7f), a = r.r(-.16f, .16f);
        vec3 q{x + r.r(-.4f, .4f), 0, z + r.r(-.4f, .4f)};
        m.st = S(rgb(0x4c4034) * r.r(.7f, 1.15f), M_WOOD, .95f, 0, .7f);
        m.cyl({q.x, WATER_Y - 1.4f, q.z}, {q.x + a, h, q.z + a}, .2f, .17f, fine ? 8 : 3, fine);
        if (fine) solid(SOL_CYL, q, {.2f, 0, .2f}, 0, RIVERBED, h, h, SF_WOOD, true);
      }
  }
  // Long shed with a shallow roof along x. Doors on the shore end; windows down both sides.
  void shed(float x0, float x1, float z0, float z1, float y, float h, unsigned wall, unsigned roof, bool fine, bool flat_ = false) {
    MB m = mb();
    m.st = S(wall, M_CORRUGATE, .8f);
    m.bbox({x0, y, z0}, {x1, y + h, z1}, 12);
    float zc = (z0 + z1) * .5f, rise = flat_ ? 0 : (z1 - z0) * .11f;
    m.st = S(roof, M_ROOF, .9f);
    if (flat_)
      m.quad({x0, y + h, z1}, {x1, y + h, z1}, {x1, y + h, z0}, {x0, y + h, z0});
    else {
      const float e = .8f;
      m.quad({x0 - e, y + h - .1f, z1 + e}, {x1 + e, y + h - .1f, z1 + e}, {x1 + e, y + h + rise, zc}, {x0 - e, y + h + rise, zc});
      m.quad({x1 + e, y + h - .1f, z0 - e}, {x0 - e, y + h - .1f, z0 - e}, {x0 - e, y + h + rise, zc}, {x1 + e, y + h + rise, zc});
      m.st = S(wall, M_CORRUGATE, .8f);
      m.quad({x1, y + h, z1}, {x1, y + h, z0}, {x1, y + h + rise, zc}, {x1, y + h, z1});
      m.quad({x0, y + h, z0}, {x0, y + h, z1}, {x0, y + h + rise, zc}, {x0, y + h, z0});
    }
    int n = std::max(1, (int)((x1 - x0) / 7));
    panes({x0, y, z1}, {1, 0, 0}, {0, 0, 1}, x1 - x0, n, 1, 4.6f, 1.7f, h - 3.0f, 3, (int)x0);
    panes({x1, y, z0}, {-1, 0, 0}, {0, 0, -1}, x1 - x0, n, 1, 4.6f, 1.7f, h - 3.0f, 3, (int)x0 + 3);
    if (!fine) return;
    solidBox({x0, y - 1, z0}, {x1, y + h, z1}, SF_METAL);
    if (rise > 0)
      for (float s : {-1.f, 1.f})
        solid(SOL_WEDGE, {(x0 + x1) * .5f, 0, zc + s * (z1 - z0) * .25f}, {(z1 - z0) * .25f, 0, (x1 - x0) * .5f}, s * -PI / 2, y + h - .3f, y + h, y + h + rise,
              SF_METAL);
    m.st = S(0x55595a, M_METAL, .6f);
    for (int i = 0; i <= n; i++) {
      float x = lerp(x0, x1, (float)i / n);
      for (float s : {-1.f, 1.f}) m.box({x, y + h * .5f, (s < 0 ? z0 : z1) + s * .08f}, {.12f, h * .5f, .08f}, 12);
    }
    for (float s : {-1.f, 1.f}) m.box({(x0 + x1) * .5f, y + .5f, (s < 0 ? z0 : z1) + s * .05f}, {(x1 - x0) * .5f, .5f, .05f}, 4);
  }
  // Roll-up doors in a wall. o: foot of the wall, r: along, n: out.
  void docks(vec3 o, vec3 r, vec3 n, float w, int k, float dw, float dh, int tag = -1) {
    MB m = facade(o, r, n);
    for (int i = 0; i < k; i++) {
      float x = (i + .5f) * w / k - dw * .5f;
      rollGate(m, x, 0, dw, dh, tGate, tag < 0 ? -1 : tag + i);
      m.st = S(0xd8a81c, M_PAINT, .7f);
      m.bbox({x - .22f, 0, .02f}, {x - .08f, 1.1f, .14f}, 16);
      m.bbox({x + dw + .08f, 0, .02f}, {x + dw + .22f, 1.1f, .14f}, 16);
    }
  }
  void say(int k, vec3 a, vec3 r, float h, float emis = .05f) { sign(a, r, {0, h, 0}, tSay[k], emis); }
  void lawn(float x0, float x1, float z0, float z1, float y) {
    MB m = mb();
    m.st = S(0x64763e, M_GRASS, .9f);
    m.quad({x0, y, z1}, {x1, y, z1}, {x1, y, z0}, {x0, y, z0});
  }
  // Leafy crown for planting in numbers: a few hundred vertices near, one blob far away.
  void grove(float x, float y, float z, float h, unsigned leaf, int seed, bool fine) {
    Rng r(seed);
    MB m = mb();
    m.st = S(0x4a3a2c, M_WOOD, .9f, 0, 1);
    m.cyl({x, y - .4f, z}, {x + r.r(-.2f, .2f), y + h * .5f, z}, h * .028f, h * .016f, fine ? 7 : 4, false);
    vec3 c{x, y + h * .66f, z}, lc = rgb(leaf) * r.r(.8f, 1.1f);
    if (!fine) {
      m.crown(c, {h * .27f, h * .34f, h * .27f}, lc * .9f, (float)seed);
      return;
    }
    for (int b = 0; b < 4; b++) {
      float a = TAU * b / 4 + r.r(0, 1);
      m.cyl({x, y + h * r.r(.3f, .45f), z}, {x + cosf(a) * h * .16f, y + h * .66f, z + sinf(a) * h * .16f}, h * .012f, h * .006f, 5, false);
    }
    for (int i = 0; i < 130; i++) {
      vec3 d = r.dir(), t = c + vec3{d.x * h * .27f, d.y * h * .34f, d.z * h * .27f} * r.r(.32f, 1.05f), n = norm(d + r.dir() * .7f),
           u = norm(cross(n, r.dir())), w = cross(n, u);
      float s = h * r.r(.055f, .090f);
      m.st = S(lc * r.r(.65f, 1.2f), M_LEAF, .85f);
      vec2 o{(float)r.i(9), (float)r.i(9)};
      uint32_t k = m.vert(t - u * s - w * s, d, o);
      m.vert(t + u * s - w * s, d, {o.x + 1, o.y});
      m.vert(t + u * s + w * s, d, {o.x + 1, o.y + 1});
      m.vert(t - u * s + w * s, d, {o.x, o.y + 1});
      m.tri(k, k + 1, k + 2);
      m.tri(k, k + 2, k + 3);
    }
    solid(SOL_CYL, {x, 0, z}, {.2f, 0, .2f}, 0, y - .5f, y + 3, y + 3, SF_WOOD, true);
  }
  static unsigned fall(Rng &r) {
    static const unsigned c[] = {0x5f7a30, 0x6c8232, 0xb79a2a, 0xc8761c, 0xa8481f, 0x4f6e2c, 0xd0a030};
    return c[r.i(7)];
  }
  // Swept-wing carrier jet, nose +x. kind: 0 twin-tail fighter, 1 single-tail attack plane.
  void jet(vec3 p, float yaw, int kind, bool fine) {
    MB m = mb();
    m.X = mAt(p, yaw);
    Finish sk = S(kind ? 0xb8bec0 : 0x8f999e, M_METAL, .55f), dk = S(0x4a5256, M_METAL, .6f);
    int seg = fine ? 14 : 6;
    m.st = sk;
    lathe(m, {-6.5f, 2.0f, 0}, {1, 0, 0}, {{.55f, 0}, {.8f, 1.2f}, {.95f, 4}, {.95f, 8}, {.72f, 11}, {.34f, 13.6f}, {.02f, 15}}, seg);
    m.st = dk;
    lathe(m, {-6.5f, 2.0f, 0}, {-1, 0, 0}, {{.55f, 0}, {.42f, .5f}, {.02f, .52f}}, seg);
    m.st = sk;
    for (float s : {-1.f, 1.f}) {
      m.st = sk;
      auto Q = [&](float x, float y, float z) { return vec3{x, y, z * s}; };
      plate(m, Q(2.6f, 2.0f, .7f), Q(-1.6f, 1.95f, 5.4f), Q(-3.3f, 1.95f, 5.4f), Q(-3.6f, 2.0f, .7f), .14f);
      plate(m, Q(-4.2f, 2.05f, .6f), Q(-6.0f, 2.05f, 2.9f), Q(-7.2f, 2.05f, 2.9f), Q(-6.7f, 2.05f, .6f), .1f);
      if (!kind) {
        plate(m, Q(-3.4f, 2.5f, .75f), Q(-5.6f, 5.0f, 1.25f), Q(-6.7f, 5.0f, 1.25f), Q(-6.0f, 2.5f, .75f), .1f);
        m.st = dk;
        m.box(Q(1.2f, 1.75f, 1.05f), {2.4f, .5f, .32f});
        m.st = sk;
      }
      if (fine) {
        m.st = S(0xe8e4d8, M_PLAIN, .6f);
        m.cyl(Q(-3.4f, 1.75f, 3.4f), Q(.2f, 1.75f, 3.4f), .12f, .1f, 8);
        m.st = S(0x2a2c2e, M_METAL, .5f);
        m.cyl(Q(-1.8f, .5f, 1.2f), Q(-1.8f, 1.6f, .7f), .07f, .07f, 6, false);
        m.st = S(0x141414, M_RUBBER, .9f);
        m.cyl(Q(-1.8f, .38f, 1.05f), Q(-1.8f, .38f, 1.35f), .38f, .38f, 14);
      }
    }
    m.st = sk;
    if (kind) plate(m, {-3.2f, 2.8f, .06f}, {-6.0f, 5.6f, .06f}, {-7.1f, 5.6f, .06f}, {-6.4f, 2.8f, .06f}, .12f);
    m.st = S(0x2a3a40, M_METAL, .12f, 0, .9f);
    m.ball({4.6f, 2.72f, 0}, {1.5f, .52f, .48f}, fine ? 14 : 6, fine ? 8 : 4);
    m.st = dk;
    m.cyl({5.2f, .3f, 0}, {5.0f, 1.5f, 0}, .08f, .08f, 6, false);
    if (fine) {
      m.st = S(0x141414, M_RUBBER, .9f);
      m.cyl({5.2f, .3f, -.12f}, {5.2f, .3f, .12f}, .3f, .3f, 14);
      vec3 f = yawDir(yaw);
      solid(SOL_BOX, p + f * .8f, {7.2f, 0, .95f}, yaw, p.y, p.y + 2.9f, p.y + 2.9f, SF_METAL, true);
      solid(SOL_BOX, p - f * 1.6f, {2.4f, 0, 5.2f}, yaw, p.y + 1.7f, p.y + 2.0f, p.y + 2.0f, SF_METAL, true);
    }
  }
  void helicopter(vec3 p, float yaw, unsigned c, unsigned trim, bool fine) {
    MB m = mb();
    m.X = mAt(p, yaw);
    m.st = S(c, M_CARPAINT, .25f);
    int s = fine ? 18 : 8;
    m.ball({.4f, 1.75f, 0}, {2.3f, 1.15f, 1.05f}, s, s / 2);
    m.st = S(trim, M_CARPAINT, .3f);
    m.cyl({-1.4f, 2.1f, 0}, {-6.4f, 2.5f, 0}, .42f, .14f, s / 2, false);
    plate(m, {-5.9f, 2.4f, .05f}, {-7.2f, 4.0f, .05f}, {-7.7f, 4.0f, .05f}, {-6.6f, 2.4f, .05f}, .1f);
    m.st = S(0x1c2a30, M_METAL, .08f, 0, 1);
    m.ball({1.25f, 1.85f, 0}, {1.55f, .88f, .97f}, s, s / 2);
    m.st = S(0x2a2c2e, M_METAL, .5f);
    m.cyl({0, 2.8f, 0}, {0, 3.35f, 0}, .14f, .1f, 8);
    for (int k = 0; k < 4; k++) {
      float a = k * PI / 2 + .5f;
      vec3 d{cosf(a), 0, sinf(a)};
      strut(m, {d.x * .2f, 3.3f, d.z * .2f}, {d.x * 5.4f, 3.16f, d.z * 5.4f}, .3f, .035f);
    }
    if (!fine) return;
    m.cyl({-6.9f, 3.0f, .2f}, {-6.9f, 3.0f, .26f}, .85f, .85f, 16);
    for (float q : {-1.05f, 1.05f}) {
      m.cyl({-1.7f, .08f, q}, {2.1f, .08f, q}, .055f, .055f, 7);
      m.cyl({2.1f, .08f, q}, {2.5f, .3f, q}, .055f, .04f, 7);
      for (float x : {-1.f, 1.1f}) m.cyl({x, .08f, q}, {x, .95f, q * .6f}, .045f, .045f, 6, false);
    }
    solid(SOL_BOX, p + yawDir(yaw) * .3f, {2.2f, 0, 1.0f}, yaw, p.y, p.y + 2.8f, p.y + 2.8f, SF_METAL, true);
    solid(SOL_BOX, p - yawDir(yaw) * 4.4f, {2.6f, 0, .25f}, yaw, p.y + 1.7f, p.y + 2.7f, p.y + 2.7f, SF_METAL, true);
  }
  // Passenger boat with glazed decks, bow +x, stern at p. decks: how many; name: sign on its side, or -1.
  void tourBoat(vec3 p, float yaw, float L, float B, int decks, unsigned hullC, unsigned band_, int name, bool fine) {
    MB m = mb();
    m.X = mAt(p, yaw);
    Finish wh = S(0xeeece4, M_PLAIN, .45f);
    float y = .1f;
    hull(m, L, B, y + .5f, 2.4f, S(hullC, M_CARPAINT, .4f), 0x5a1e18, fine ? 14 : 7, .6f, .8f, .86f);
    m.st = S(0x8a8f8e, M_PLAIN, .8f);
    deckTop(m, L, B, y, .6f, .86f, 0, fine ? 12 : 6);
    float a = L * .06f, b = L * .74f, w = B * .5f - .55f;
    for (int d = 0; d < decks; d++) {
      float y0 = y + d * 2.6f, k = d * .8f;
      m.st = wh;
      m.bbox({a + k, y0, -w}, {b - k * 2, y0 + .85f, w}, 4);
      m.bbox({a + k - .4f, y0 + 2.35f, -w - .25f}, {b - k * 2 + .6f, y0 + 2.6f, w + .25f});
      m.st = S(band_, M_PLAIN, .5f);
      m.bbox({a + k, y0 + .85f, -w - .02f}, {b - k * 2, y0 + 1.0f, w + .02f}, 12);
      for (int s = 0; s < 2; s++) {
        MB q = facade(xform(m.X, {s ? b - k * 2 : a + k, y0 + 1, s ? -w : w}), xdir(m.X, {s ? -1.f : 1.f, 0, 0}), xdir(m.X, {0, 0, s ? -1.f : 1.f}));
        q.st = S(0xffffff, M_WINDOW, .1f);
        float l = b - a - 3 * k;
        q.quadUV({0, 0, 0}, {l, 0, 0}, {l, 1.36f, 0}, {0, 1.36f, 0}, {s * 40.f + d * 13, 1, s * 40.f + d * 13 + l, 2.36f});
        q.st = wh;
        if (fine)
          for (float x = 0; x <= l; x += 2.4f) q.bbox({x - .07f, 0, 0}, {x + .07f, 1.36f, .05f}, 16);
      }
      m.st = S(0x24343a, M_METAL, .1f, 0, .9f);
      m.quad({b - k * 2, y0 + 1, w}, {b - k * 2, y0 + 1, -w}, {b - k * 2, y0 + 2.36f, -w}, {b - k * 2, y0 + 2.36f, w});
      m.quad({a + k, y0 + 1, -w}, {a + k, y0 + 1, w}, {a + k, y0 + 2.36f, w}, {a + k, y0 + 2.36f, -w});
    }
    float yt = y + decks * 2.6f;
    m.st = wh;
    m.bbox({b * .55f, yt, -1.6f}, {b * .55f + 3.4f, yt + 1, 1.6f}, 4);
    m.st = S(0x24343a, M_METAL, .1f, 0, .9f);
    m.bbox({b * .55f + .05f, yt + 1, -1.55f}, {b * .55f + 3.35f, yt + 1.7f, 1.55f}, 12);
    m.st = wh;
    m.bbox({b * .55f - .3f, yt + 1.7f, -1.9f}, {b * .55f + 3.8f, yt + 1.9f, 1.9f});
    m.cyl({b * .5f, yt, 0}, {b * .5f, yt + 4.6f, 0}, .07f, .04f, 6, false);
    if (name >= 0)
      for (int s = 0; s < 2; s++) {
        float w2 = L * .44f;
        decal(m, {s ? a + L * .56f : a + L * .12f, -1.25f, s ? -B * .5f - .06f : B * .5f + .06f}, {s ? -w2 : w2, 0, 0}, {0, w2 * .115f, 0}, tSay[name]);
      }
    if (!fine) return;
    m.st = S(0xb8bcbc, M_METAL, .4f, 0, .7f);
    for (float s : {-1.f, 1.f})
      for (float h : {.5f, 1.f}) {
        m.cyl({a + decks * .8f, yt + h, s * w}, {b - decks * 1.6f, yt + h, s * w}, .025f, .025f, 5, false);
        if (h > .9f)
          for (float x = a + decks * .8f; x < b - decks * 1.6f; x += 2) m.cyl({x, yt, s * w}, {x, yt + 1, s * w}, .02f, .02f, 5, false);
      }
    hullSolid(p, yaw, L, B, y, SF_METAL);
    vec3 f = yawDir(yaw);
    solid(SOL_BOX, p + f * ((a + b) * .5f), {(b - a) * .5f, 0, w}, yaw, y, yt, yt, SF_METAL);
  }
  void container(MB &m, vec3 lo, bool alongX, unsigned c, int tag, float L = 12.2f) {
    vec3 h = alongX ? vec3{L * .5f, 1.3f, 1.22f} : vec3{1.22f, 1.3f, L * .5f}, q = lo + vec3{alongX ? L * .5f : 1.22f, 1.3f, alongX ? 1.22f : L * .5f};
    m.st = S(c, M_CORRUGATE, .7f);
    m.box(q, h, 4);
    if (tag >= 0) {
      float s = tag & 1 ? 1.f : -1.f, w = 6;
      if (alongX)
        decal(m, {q.x - s * w * .5f, lo.y + .7f, q.z + s * 1.235f}, {s * w, 0, 0}, {0, w * .2f, 0}, tSay[32 + (tag >> 1) % 6]);
      else
        decal(m, {q.x + s * 1.235f, lo.y + .7f, q.z + s * w * .5f}, {0, 0, -s * w}, {0, w * .2f, 0}, tSay[32 + (tag >> 1) % 6]);
    }
  }

  // USS Vigilance: flight deck 15 m above the river, reached by a long ramp from the pier; a stunt jump over the bow.
  void carrier(bool fine) {
    const float XS = CARRIER_STERN.x, L = CARRIER_LENGTH, ZC = CARRIER_STERN.z, Y = CARRIER_STERN.y, B = 32;
    MB m = mb();
    vec3 p{XS, 0, ZC};
    m.X = mAt(p, PI);
    Finish gr = S(0x6d777c, M_PLAIN, .6f), dk = S(0x4b5054, M_ASPHALT, .9f);
    hull(m, L - 4, B - 4, Y - 1.4f, 14, S(0x7c868a, M_METAL, .75f, 0, .25f), 0x4e1d1a, fine ? 26 : 12, .62f, .0f, .8f);
    std::vector<vec2> o = {{0, -17},         {L * .42f, -17}, {L * .60f, -14}, {L * .97f, -9.5f}, {L, -7},        {L, 7},
                           {L * .97f, 9.5f}, {L * .78f, 14},  {L * .70f, 21},  {L * .22f, 21},    {L * .12f, 15}, {0, 15}};
    m.st = dk;
    for (size_t i = 0; i + 1 < o.size() / 2; i++) {
      vec2 a = o[i], b = o[i + 1], c = o[o.size() - 2 - i], d = o[o.size() - 1 - i];
      m.quad({d.x, Y, d.y}, {c.x, Y, c.y}, {b.x, Y, b.y}, {a.x, Y, a.y});
      m.st = S(0x5a6266, M_METAL, .7f);
      m.quad({a.x, Y - 1.6f, a.y}, {b.x, Y - 1.6f, b.y}, {c.x, Y - 1.6f, c.y}, {d.x, Y - 1.6f, d.y});
      m.st = dk;
    }
    m.st = gr;
    for (size_t i = 0; i < o.size(); i++) {
      vec2 a = o[i], b = o[(i + 1) % o.size()];
      m.quad({b.x, Y - 1.6f, b.y}, {a.x, Y - 1.6f, a.y}, {a.x, Y, a.y}, {b.x, Y, b.y});
    }
    const mat4 M0 = m.X;
    auto W_ = [&](vec3 q) { return xform(M0, q); };
    auto mark = [&](vec2 a, vec2 b, float w, unsigned c) {
      m.st = S(c, M_PAINT, .8f);
      vec2 d = norm(b - a), n{-d.y * w * .5f, d.x * w * .5f};
      m.quad({a.x + n.x, Y + .012f, a.y + n.y}, {b.x + n.x, Y + .012f, b.y + n.y}, {b.x - n.x, Y + .012f, b.y - n.y}, {a.x - n.x, Y + .012f, a.y - n.y});
    };
    mark({3, -5}, {L * .72f, 13}, .5f, 0xe8e4d8);
    mark({5, -14}, {L * .55f, 2}, .4f, 0xe8e4d8);
    for (int i = 0; i < 9; i++) {
      vec2 a{6.f + i * 14, -9 + i * 1.7f};
      mark(a, a + vec2{7, .85f}, .35f, 0xd8a81c);
    }
    mark({L * .6f, -6}, {L - 4, -4}, .35f, 0xd8d4c8);
    mark({L * .6f, 6}, {L - 4, 4}, .35f, 0xd8d4c8);
    m.st = S(0xffffff, M_SIGN, .8f);
    m.quadUV({L - 12, Y + .02f, 5}, {L - 12, Y + .02f, -5}, {L - 22, Y + .02f, -5}, {L - 22, Y + .02f, 5}, tSay[2]);
    for (int s = 0; s < 2; s++) decal(m, {s ? L - 9.f : L - 25, Y - 6.5f, s ? -6.9f : 6.9f}, {s ? -14.f : 14, 0, s ? -5.f : -5.f}, {0, 5, 0}, tSay[2]);
    const float ix = L * .47f;
    m.st = gr;
    auto bx = [&](vec3 lo, vec3 hi) {
      m.bbox(lo, hi, 4);
      if (fine) {
        vec3 a = W_(lo), b = W_(hi);
        solidBox({std::min(a.x, b.x), lo.y, std::min(a.z, b.z)}, {std::max(a.x, b.x), hi.y, std::max(a.z, b.z)}, SF_METAL);
      }
    };  // the island, on the starboard side
    bx({ix, Y, -16.6f}, {ix + 26, Y + 6, -10});
    bx({ix + 3, Y + 6, -16.2f}, {ix + 22, Y + 9.4f, -10.6f});
    bx({ix + 6, Y + 9.4f, -15.8f}, {ix + 18, Y + 12.4f, -10});
    m.bbox({ix + 8, Y + 12.4f, -15}, {ix + 13, Y + 18, -11.5f}, 4);
    m.st = S(0x26292b, M_METAL, .6f);
    m.bbox({ix + 7.8f, Y + 18, -15.2f}, {ix + 13.2f, Y + 19, -11.3f}, 4);
    m.st = S(0x24343a, M_METAL, .1f, 0, .9f);
    m.bbox({ix + 5.9f, Y + 10.6f, -15.9f}, {ix + 18.1f, Y + 11.8f, -9.9f}, 12);
    m.st = S(0x6a7276, M_METAL, .6f);
    m.cyl({ix + 15.5f, Y + 12, -13}, {ix + 15.5f, Y + 31, -13}, .45f, .18f, fine ? 8 : 4, false);
    for (float h : {19.f, 23.f, 27.f}) m.bbox({ix + 15.2f, Y + h, -13 - (31 - h) * .4f}, {ix + 15.8f, Y + h + .25f, -13 + (31 - h) * .4f});
    m.bbox({ix + 13.4f, Y + 22, -15.6f}, {ix + 13.8f, Y + 25, -10.4f});
    for (int k = 0; k < 2; k++) decal(m, {ix + (k ? 25.f : 1), Y + 2.6f, k ? -16.65f : -9.95f}, {k ? -10.f : 10, 0, 0}, {0, 2.4f, 0}, tSay[1]);
    struct Pk {
      float x, z, a;
      int k;
    };
    for (Pk q : {Pk{L * .70f, 16.6f, -2.6f, 0}, Pk{L * .60f, 15.6f, -2.6f, 0},
                 Pk{L * .50f, 16.6f, -2.6f, 0}, Pk{L * .40f, 16.6f, -2.6f, 1}})
      jet(W_({q.x, Y, q.z}), PI + q.a, q.k, fine);
    // Two operational jets take the stern display slots. Stripes converge into the launch lane.
    for (int bay = 0; bay < 2; ++bay) {
      float z = ZC - carrierStand(bay).z;
      mark({34, z - 5.6f}, {34, z + 5.6f}, .22f, 0xf2bd3a);
      mark({54, z}, {110, z * .45f}, .21f, 0xf2bd3a);
    }
    // the ramp up from the pier, and the pier's gangway shed
    vec3 a{-500, CURB, 17}, b{-606, Y, 17};
    Way w({a, b});
    ribbon(w, 0, 1, -3.4f, 3.4f, .01f, S(0x9a958a, M_SIDEWALK, .9f));
    m.X = mat4();
    m.st = S(0x7f8a8e, M_METAL, .6f);
    m.quad({a.x, -.3f, 20.4f}, {b.x, Y - .5f, 20.4f}, {b.x, Y - .5f, 13.6f}, {a.x, -.3f, 13.6f});
    for (float z : {13.6f, 20.4f}) {
      strut(m, {a.x, a.y - .1f, z}, {b.x, b.y - .1f, z}, .14f, .5f);
      if (z < 17) strut(m, {a.x, a.y + 1, z}, {b.x, b.y + 1, z}, .07f, .07f);
    }
    m.st = S(0x9a958a, M_SIDEWALK, .9f);
    m.bbox({-618, Y - .5f, 13.6f}, {-606, Y, 26.2f});
    m.st = S(0x7f8a8e, M_METAL, .6f);
    for (float x = -524; x > -620; x -= 15) {
      float y = std::min(Y, lerp(CURB, Y, (-500 - x) / 106)) - .5f;
      for (float z : {14.f, 20.f}) m.cyl({x, CURB, z}, {x, y, z}, .2f, .2f, 8, false);
      if (fine) solidBox({x - .25f, 0, 13.75f}, {x + .25f, y, 20.25f}, SF_METAL, true);
    }
    for (float z : {7.8f, 0.f})
      if (z > 1) {
        m.st = S(0xffffff, M_PLAIN);
        shed(-560, -492, 3.4f, 11.2f, CURB, 5, 0xd8d8d0, 0x4c5a66, fine);
        say(1, {-491.6f, 3, 11.2f}, {0, 0, -7.8f}, 1.6f);
      }
    if (!fine) return;
    slope(a, b, 3.4f, 1.2f, 0, SF_METAL, false, .2f);
    slope({a.x - 14, a.y + 1.98f, 13.6f}, {b.x, b.y, 13.6f}, .06f, .2f, 1.04f, SF_METAL, true);
    rail({{a.x, a.y + 1.05f, 13.6f}, {b.x, b.y + 1.05f, 13.6f}}, SF_METAL, "Gangway Rail");
    solidBox({-618, Y - 1.6f, 13.6f}, {-606, Y, 26.2f}, SF_METAL);
    for (vec2 z : {vec2{13.6f, 13.7f}}) solidBox({-618, Y, z.x}, {-606, Y + 1.04f, z.y}, SF_METAL, true);
    hullSolid(p, PI, L - 4, B - 4, Y - 1.4f);
    auto wp = [&](std::initializer_list<int> id) {
      Poly q;
      for (int i : id) {
        vec3 v = W_({o[i].x, 0, o[i].y});
        q.push_back({v.x, v.z});
      }
      solidPoly(q, Y - 1.6f, Y, SF_ASPHALT);
    };
    wp({0, 1, 2, 9, 10, 11});
    wp({2, 3, 6, 7, 8, 9});
    wp({3, 4, 5, 6});
    // safety nets along the deck edge, catwalk lights, planes' chocks and the jump
    m.st = S(0xb8a030, M_PAINT, .7f);
    for (size_t i = 0; i < o.size(); i++) {
      vec3 u = W_({o[i].x, Y + .06f, o[i].y}), v = W_({o[(i + 1) % o.size()].x, Y + .06f, o[(i + 1) % o.size()].y});
      if (i == 4) continue;
      m.st = S(0xc0b04a, M_METAL, .6f);
      strut(m, u, v, .22f, .14f);
      rail({u + vec3{0, .08f, 0}, v + vec3{0, .08f, 0}}, SF_METAL, "Flight Deck Edge");
    }
    kicker(XS - L + 9, ZC, PI, 7, 4, 2.6f, Y);
    say(3, {XS - L * .5f, Y + .02f, ZC - 1}, {-1, 0, 0}, .01f);
    ladder({XS - 60, WATER_Y, ZC + 16}, PI / 2, Y - WATER_Y);
  }
  void submarine(vec3 p, bool fine) {
    MB m = mb();
    m.X = mAt(p, PI);
    m.st = S(0x24282a, M_METAL, .6f);
    int s = fine ? 20 : 8;
    lathe(m, {0, WATER_Y + .2f, 0}, {1, 0, 0}, {{.1f, 0}, {1.4f, 8}, {2.7f, 20}, {2.9f, 32}, {2.9f, 66}, {2.4f, 78}, {1.3f, 84}, {.05f, 87}}, s);
    m.bbox({44, .4f, -.85f}, {53, 6.2f, .85f}, 4);
    m.bbox({47, 4.6f, -3}, {49, 4.8f, 3});
    m.bbox({22, .4f, -1.0f}, {66, .9f, 1.0f}, 4);
    m.cyl({50, 6, 0}, {50, 9.4f, 0}, .12f, .1f, 6);
    m.cyl({47.5f, 6, .3f}, {47.5f, 8.4f, .3f}, .09f, .08f, 6);
    m.st = S(0xffffff, M_SIGN);
    decal(m, {45.5f, 2.6f, .87f}, {5, 0, 0}, {0, 1.7f, 0}, tSay[4]);
    decal(m, {50.5f, 2.6f, -.87f}, {-5, 0, 0}, {0, 1.7f, 0}, tSay[4]);
    if (fine) {
      solidBox({p.x - 82, RIVERBED, p.z - 2.4f}, {p.x - 6, .9f, p.z + 2.4f}, SF_METAL);
      solidBox({p.x - 53, .9f, p.z - .85f}, {p.x - 44, 6.2f, p.z + .85f}, SF_METAL);
      rail({{p.x - 22, .92f, p.z + 1}, {p.x - 66, .92f, p.z + 1}}, SF_METAL, "Submarine");
    }
  }
  // Delta-winged airliner of another age, on a barge.
  void airliner(vec3 p, float yaw, bool fine) {
    MB m = mb();
    m.X = mAt(p, yaw);
    Finish wh = S(0xf2f1ec, M_CARPAINT, .3f);
    int s = fine ? 18 : 8;
    m.st = wh;
    lathe(m, {-24, 5.2f, 0}, {1, 0, 0}, {{.06f, 0}, {.9f, 8}, {1.45f, 16}, {1.45f, 42}, {1.1f, 49}, {.5f, 54}, {.04f, 58}}, s);
    for (float q : {-1.f, 1.f}) {
      auto Q = [&](float x, float z) { return vec3{x, 4.6f, z * q}; };
      plate(m, Q(20, .8f), Q(2, 4.2f), Q(-16, 4.2f), Q(-18, .8f), .4f);
      plate(m, Q(2, 4.2f), Q(-13, 12.4f), Q(-16.5f, 12.4f), Q(-16, 4.2f), .25f);
      m.st = S(0xb8bcc0, M_METAL, .4f);
      m.box(Q(-11, 5.6f) - vec3{0, 1.1f, 0}, {5.5f, .8f, 1.3f});
      m.st = wh;
      m.st = S(0x2a2c2e, M_METAL, .6f);
      m.cyl({-4, 0, q * 3.4f}, {-4, 4.3f, q * 3.4f}, .2f, .2f, 6, false);
      m.st = wh;
    }
    plate(m, {-10, 6.4f, .12f}, {-22, 12.6f, .12f}, {-26, 12.6f, .12f}, {-23, 6, .12f}, .24f);
    m.st = S(0x2a2c2e, M_METAL, .6f);
    m.cyl({19, 0, 0}, {19, 4.2f, 0}, .18f, .18f, 6, false);
    m.st = S(0x24343a, M_METAL, .15f, 0, .8f);
    for (float q : {-1.f, 1.f}) m.bbox({-6, 5.55f, q * 1.40f - .05f}, {22, 5.8f, q * 1.40f + .05f}, 12);
    decal(m, {2, 6.0f, 1.32f}, {12, 0, 0}, {0, .85f, 0}, tSay[5]);
    decal(m, {14, 6.0f, -1.32f}, {-12, 0, 0}, {0, .85f, 0}, tSay[5]);
    if (fine) {
      vec3 f = yawDir(yaw);
      solid(SOL_BOX, p + f * 3, {26, 0, 1.4f}, yaw, 3.6f, 6.6f, 6.6f, SF_METAL);
      solid(SOL_BOX, p - f * 9, {9, 0, 10}, yaw, 4.2f, 4.65f, 4.65f, SF_METAL, true);
    }
  }
  // The cruise ship at the passenger terminal.
  void liner(bool fine) {
    const float XS = -486, L = 212, B = 27, ZC = -334;
    vec3 p{XS, 0, ZC};
    MB m = mb();
    m.X = mAt(p, PI);
    Finish wh = S(0xf2f0ea, M_PLAIN, .45f);
    hull(m, L, B, 7.5f, 16, S(0x1d2c52, M_CARPAINT, .45f), 0x7a2018, fine ? 26 : 12, .68f, 2.2f, .85f);
    m.st = S(0xa8805a, M_WOOD, .8f, 0, .4f);
    deckTop(m, L, B, 7.5f, .68f, .85f, 2.2f, fine ? 20 : 8);
    const int N = 6;
    for (int d = 0; d < N; d++) {
      float x0 = 10 + d * 1.6f, x1 = L * .80f - d * 4.2f, w = B * .5f - .6f - (d > 3 ? 1.2f : 0), y = 7.5f + d * 2.9f;
      m.st = wh;
      m.bbox({x0, y, -w}, {x1, y + 2.9f, w}, 4);
      m.bbox({x0 - .8f, y + 2.7f, -w - .6f}, {x1 + 1.2f, y + 2.9f, w + .6f});
      for (int s = 0; s < 2; s++) {
        MB q = facade(xform(m.X, {s ? x1 : x0, y, s ? -w : w}), xdir(m.X, {s ? -1.f : 1.f, 0, 0}), xdir(m.X, {0, 0, s ? -1.f : 1.f}));
        float l = x1 - x0;
        q.st = S(0xffffff, M_WINDOW, .1f);
        q.quadUV({1, .5f, .03f}, {l - 1, .5f, .03f}, {l - 1, 2.3f, .03f}, {1, 2.3f, .03f}, {d * 31.f + s * 77, .9f, d * 31.f + s * 77 + l - 2, 2.7f});
        if (fine) {
          q.st = wh;
          for (float x = 1; x < l; x += 3.1f) q.bbox({x - .09f, 0, 0}, {x + .09f, 2.7f, .5f}, 16);
          q.st = S(0x8fb0b8, M_METAL, .2f, 0, .6f);
          q.quad({1, .1f, .52f}, {l - 1, .1f, .52f}, {l - 1, 1.0f, .52f}, {1, 1.0f, .52f});
        }
      }
      m.st = S(0x24343a, M_METAL, .12f, 0, .9f);
      if (d >= 3) m.bbox({x1 - .1f, y + .9f, -w + .4f}, {x1 + .04f, y + 2.2f, w - .4f}, 12);
    }
    float yt = 7.5f + N * 2.9f;
    m.st = wh;
    m.bbox({60, yt, -8}, {120, yt + 3, 8}, 4);
    m.st = S(0x2f86b8, M_METAL, .08f, 0, .4f);
    m.quad({28, yt + .06f, 4}, {48, yt + .06f, 4}, {48, yt + .06f, -4}, {28, yt + .06f, -4});
    m.st = S(0xd8481f, M_CARPAINT, .4f);
    for (float x : {66.f, 88.f}) {
      vec3 a{x, yt + 3, 0}, b{x - 3.4f, yt + 12.5f, 0};
      m.cyl(a, b, 3.6f, 3.1f, fine ? 20 : 8, false);
      m.st = S(0x1d2c52, M_PLAIN, .5f);
      m.cyl(b - vec3{0, 1.8f, 0}, b + vec3{-.1f, .2f, 0}, 3.2f, 3.2f, fine ? 20 : 8);
      m.st = S(0xd8481f, M_CARPAINT, .4f);
    }
    m.st = wh;
    m.cyl({112, yt + 3, 0}, {110, yt + 15, 0}, .5f, .2f, 8, false);
    m.bbox({109.6f, yt + 9, -4}, {111.4f, yt + 9.4f, 4});
    for (int s = 0; s < 2; s++) {
      float z = (B * .5f + .9f) * (s ? -1 : 1);
      if (fine || s == 0)
        for (float x = 24; x < 150; x += 12) {
          m.st = S(0xe8641c, M_CARPAINT, .4f);
          m.ball({x, 11.2f, z}, {4.0f, 1.0f, 1.1f}, fine ? 10 : 6, fine ? 6 : 4);
          m.st = wh;
          m.box({x, 11.8f, z}, {3.2f, .7f, .9f});
        }
      decal(m, {s ? L * .93f : L * .72f, 4.6f, s ? -B * .5f + .8f : B * .5f - .8f}, {s ? -L * .2f : L * .2f, 0, s ? -4.2f : -4.2f}, {0, 2.9f, 0}, tSay[6]);
    }
    decal(m, {-.1f, 3, -7}, {0, 0, 14}, {0, 1.6f, 0}, tSay[6]);
    if (fine) {
      hullSolid(p, PI, L, B, 7.5f);
      solidBox({XS - L * .80f, 7.5f, ZC - B * .5f + .6f}, {XS - 10, yt, ZC + B * .5f - .6f}, SF_METAL);
      m.X = mat4();
      m.st = S(0xe8e8e2, M_METAL, .6f);
      strut(m, {-560, 9.6f, -315}, {-560, 9.6f, -320}, 3, 3);
    }
  }
  // A sand barge moored off the end of a jump: x1 its near end, L its length. The sand runs up at the far end, so that what lands on it stays on it.
  void landing(float x1, float zc, float L, bool fine) {
    const float Y = .9f, B = 10, x0 = x1 - L;
    MB m = mb();
    m.st = S(0x6a4438, M_METAL, .8f);
    m.bbox({x0, WATER_Y - 1.2f, zc - B}, {x1, Y, zc + B}, 4 | 8);
    const Finish sand = S(0xb89a68, M_ROOF, .95f), rim = S(0xd8a81c, M_METAL, .7f);
    m.st = sand;
    m.quad({x0 + 12, Y, zc + B}, {x1, Y, zc + B}, {x1, Y, zc - B}, {x0 + 12, Y, zc - B});
    m.quad({x0, Y + 3, zc + B}, {x0 + 12, Y, zc + B}, {x0 + 12, Y, zc - B}, {x0, Y + 3, zc - B});
    m.st = S(0x6a4438, M_METAL, .8f);
    for (float s : {-1.f, 1.f}) {
      vec3 a{x0, Y, zc + s * B}, b{x0 + 12, Y, zc + s * B}, c{x0, Y + 3, zc + s * B};
      if (s > 0)
        m.quad(a, b, b, c);
      else
        m.quad(b, a, c, b);
    }
    m.quad({x0, Y, zc - B}, {x0, Y, zc + B}, {x0, Y + 3, zc + B}, {x0, Y + 3, zc - B});
    m.st = rim;
    for (float s : {-1.f, 1.f}) m.bbox({x0 + 12, Y, zc + s * (B - .15f) - .15f}, {x1, Y + .45f, zc + s * (B - .15f) + .15f}, 4);
    m.st = S(0xf2f0e8, M_PAINT, .8f);
    for (int i = 0; i < 3; i++) {
      float x = x1 - 10 - i * 15.f;
      for (float s : {-1.f, 1.f}) m.quad({x - 4, Y + .015f, zc}, {x, Y + .015f, zc + s * 4}, {x + 1.6f, Y + .015f, zc + s * 4}, {x - 2.4f, Y + .015f, zc});
    }
    if (!fine) return;
    solidBox({x0, RIVERBED, zc - B}, {x1, Y, zc + B}, SF_DIRT);
    solid(SOL_WEDGE, {x0 + 6, 0, zc}, {6, 0, B}, PI, Y - .5f, Y, Y + 3, SF_DIRT);
    for (float s : {-1.f, 1.f}) {
      solidBox({x0 + 12, Y, zc + s * (B - .15f) - .15f}, {x1, Y + .45f, zc + s * (B - .15f) + .15f}, SF_METAL, true);
      ladder({x1 - 20, WATER_Y, zc + s * B}, s * PI / 2, Y - WATER_Y);
      ladder({x0 + 20, WATER_Y, zc + s * B}, s * PI / 2, Y - WATER_Y);
    }
    ladder({x1, WATER_Y, zc}, 0, Y - WATER_Y);
  }
  // Passenger terminal: a long two-storey shed whose roof is a car park reached by a ramp, with a jump off its river end.
  void terminal(bool fine) {
    const float X0 = -694, X1 = -492, Z0 = -306, Z1 = -240, H = 9;
    pier(-700, SHORE_W, -314, -232, fine, S(0x8c867a, M_SIDEWALK, .9f));
    MB m = mb();
    m.st = S(0xc8c0ae, M_STONE, .85f, 0, .5f);
    m.bbox({X0, CURB, Z0}, {X1, H, Z1}, 12);
    m.st = S(0x4a4a4c, M_ASPHALT, .9f);
    m.quad({X0, H, Z1}, {X1, H, Z1}, {X1, H, Z0}, {X0, H, Z0});
    int n = 28;
    for (int f = 0; f < 2; f++) {
      panes({X0, CURB, Z1}, {1, 0, 0}, {0, 0, 1}, X1 - X0, n, 1, 5.4f, 2.3f, .9f + f * 4.3f, 3, 11 + f);
      panes({X1, CURB, Z0}, {-1, 0, 0}, {0, 0, -1}, X1 - X0, n, 1, 5.4f, 2.3f, .9f + f * 4.3f, 3, 15 + f);
    }
    m.st = S(0x2f5f86, M_PLAIN, .6f);
    m.bbox({X0 - .3f, 4.3f, Z0 - .3f}, {X1 + .3f, 4.9f, Z1 + .3f});
    // portal toward the avenue
    m.st = S(0x2f5f86, M_PLAIN, .6f);
    m.bbox({X1, CURB, -291}, {X1 + 5, 11.5f, -289}, 4);
    m.bbox({X1, CURB, -257}, {X1 + 5, 11.5f, -255}, 4);
    m.bbox({X1, 8.6f, -291}, {X1 + 5, 11.5f, -255});
    say(7, {X1 + 5.06f, 9.0f, -257}, {0, 0, -32}, 2.1f, .15f);
    panes({X1, CURB, -240}, {0, 0, -1}, {1, 0, 0}, 14, 3, 2, 3.6f, 2.3f, .9f, 4.3f, 21);
    // roof ramp along the south side
    vec3 a{-490, CURB, -236}, b{-574, H, -236};
    Way w({a, b});
    ribbon(w, 0, 1, -3.8f, 3.8f, .012f, S(0x4a4a4c, M_ASPHALT, .9f));
    m.st = S(0xb8b0a0, M_STONE, .85f, 0, 1);
    m.quadFacing({a.x, CURB, -232.2f}, {b.x, CURB, -232.2f}, {b.x, b.y, -232.2f}, {a.x, a.y, -232.2f}, {0, 0, 1});
    m.quadFacing({b.x, CURB, -232.2f}, {b.x, CURB, -239.8f}, {b.x, b.y, -239.8f}, {b.x, b.y, -232.2f}, {b.x - a.x, 0, 0});
    m.bbox({-586, CURB, -240}, {-574, H, -232.2f}, 4);
    wall(w, 0, 1, -3.7f, .24f, 0, .8f, S(0xb8b0a0, M_STONE, .85f, 0, 1), S(0xc4bdae, M_STONE));
    m.st = S(0xb8b0a0, M_STONE, .85f, 0, 1);
    auto par = [&](vec3 lo, vec3 hi) {
      m.bbox(lo, hi, 4);
      if (fine) solidBox(lo, hi, SF_CONCRETE, true);
    };
    par({X0, H, Z0}, {X1, H + .85f, Z0 + .3f});
    par({X1 - .3f, H, Z0}, {X1, H + .85f, Z1});
    par({-574, H, Z1 - .3f}, {X1, H + .85f, Z1});
    par({X0, H, Z1 - .3f}, {-586, H + .85f, Z1});
    par({-586, H, -232.5f}, {-574, H + .85f, -232.2f});
    par({-586.3f, H, Z1}, {-586, H + .85f, -232.2f});
    par({X0, H, Z0}, {X0 + .3f, H + .85f, -279});
    par({X0, H, -267}, {X0 + .3f, H + .85f, Z1});
    m.st = S(0x9c9688, M_STONE, .8f);
    m.bbox({-640, H, -290}, {-633, H + 3, -284}, 4);
    if (fine) solidBox({-640, H, -290}, {-633, H + 3, -284}, SF_CONCRETE);
    landing(-718, -273, 70, fine);
    if (!fine) return;
    solidBox({X0, CURB, Z0}, {X1, H, Z1}, SF_CONCRETE);
    solidBox({-586, CURB, Z1}, {-574, H, -232.2f}, SF_CONCRETE);
    slope(a, b, 3.8f, 12, 0, SF_ASPHALT);
    slope(a + vec3{0, 0, 3.7f}, b + vec3{0, 0, 3.7f}, .12f, 0, .8f, SF_CONCRETE, true);
    rail({a + vec3{0, .82f, 3.7f}, b + vec3{0, .82f, 3.7f}}, SF_CONCRETE, "Terminal Ramp");
    rail({{X1, H + .87f, Z0 + .15f}, {X0, H + .87f, Z0 + .15f}}, SF_CONCRETE, "Terminal Roof");
    rail({{X1 - .15f, H + .87f, Z1}, {X1 - .15f, H + .87f, Z0}}, SF_CONCRETE, "Terminal Roof");
    m.st = S(0xe8e4d8, M_PAINT, .7f);
    for (float z : {-300.f, -285.f, -262.f, -247.f})
      for (float x = X0 + 14; x < X1 - 6; x += 3.1f) {
        if (x > -645 && x < -628 && z > -290 && z < -255) continue;
        if (x < -570 && x > -592 && z > -250) continue;
        m.st = S(0xe8e4d8, M_PAINT, .7f);
        float a0 = z - 2.6f;
        m.quad({x, H + .012f, a0 + 5.2f}, {x + .1f, H + .012f, a0 + 5.2f}, {x + .1f, H + .012f, a0}, {x, H + .012f, a0});
      }
    for (float x : {-660.f, -600.f, -540.f})
      for (float z : {-292.f, -254.f}) prop(PR_LAMP, {x, H, z}, z < -270 ? PI / 2 : -PI / 2);
    kicker(-687, -273, PI, 6, 3.4f, 2.4f, H);
    docks({X1, CURB, -258}, {0, 0, -1}, {1, 0, 0}, 30, 4, 5, 3.8f);
  }
  void drivingRange(bool fine) {
    const float X0 = -690, Z0 = 772, Z1 = 830, ZB = Z0 + 11;
    pier(X0, SHORE_W, Z0, Z1, fine, S(0x8c867a, M_SIDEWALK, .9f));
    lawn(X0 + 2, -520, Z0 + 2, Z1 - 2, CURB + .03f);
    MB m = mb();
    m.st = S(0xb8b0a0, M_STONE, .8f, 0, 1);
    for (int f = 0; f < 4; f++) m.bbox({-516, CURB + f * 3.3f - (f ? .3f : 0), ZB}, {-504, CURB + f * 3.3f + (f ? 0 : .05f), Z1 - 3});
    m.st = S(0x3c5a4a, M_PLAIN, .6f);
    m.bbox({-504, CURB, ZB}, {-494, CURB + 13.2f, Z1 - 3}, 4);
    panes({-494, CURB, Z1 - 3}, {0, 0, -1}, {1, 0, 0}, Z1 - ZB - 3, 11, 4, 3.2f, 1.8f, 1, 3.3f, 61);
    say(8, {-493.9f, 10.2f, Z1 - 5}, {0, 0, -40}, 3.0f, .2f);
    for (int f = 0; f < 4; f++)
      for (float z = ZB + 1; z < Z1 - 3; z += fine ? 3.4f : 13.f) {
        m.st = S(0xb8b0a0, M_STONE, .8f, 0, 1);
        m.bbox({-515.8f, CURB + f * 3.3f, z - .15f}, {-515.4f, CURB + f * 3.3f + 3, z + .15f}, 12);
        if (fine) {
          m.st = S(f & 1 ? 0x2f6a4a : 0x346e8a, M_PLAIN, .7f);
          m.box({-511, CURB + f * 3.3f + .55f, z}, {1.6f, .5f, .04f});
          m.st = S(0x3f7a3a, M_GRASS, .9f);
          m.box({-513.6f, CURB + f * 3.3f + .03f, z + 1.7f}, {.8f, .03f, .8f});
        }
      }
    m.st = S(0x5c4a38, M_WOOD);
    m.bbox({-516.4f, CURB + 13, ZB - 1}, {-493.5f, CURB + 13.4f, Z1 - 2});
    for (int i = 0; i < 6; i++) {
      float x = -550 - i * 24.f, z = 801 + (i % 3 - 1) * 14.f;
      m.st = S(0xe8e4d8, M_PAINT, .8f);
      m.cyl({x, CURB + .02f, z}, {x, CURB + .05f, z}, 5.f - i * .3f, 5.f - i * .3f, fine ? 28 : 12);
      m.st = S(i & 1 ? 0xc22a2a : 0x2a5ac2, M_PAINT, .8f);
      m.cyl({x, CURB + .03f, z}, {x, CURB + .07f, z}, 2.6f, 2.6f, fine ? 24 : 10);
      m.st = S(0xe8e4d8, M_METAL);
      m.cyl({x, CURB, z}, {x, CURB + 3, z}, .05f, .05f, 5, false);
      plate(m, {x, CURB + 3, z}, {x - 1.2f, CURB + 2.7f, z}, {x, CURB + 2.3f, z}, {x, CURB + 2.6f, z}, .02f);
    }
    const float H = 42;  // the net is torn away below at the end of the kicker
    m.st = S(0x4a5a52, M_METAL, .6f);
    std::vector<vec3> post;
    for (float x = -520; x > X0; x -= 24) {
      post.push_back({x, 0, Z0 + 1});
    }
    post.push_back({X0 + 1, 0, Z0 + 1});
    post.push_back({X0 + 1, 0, (Z0 + Z1) * .5f});
    post.push_back({X0 + 1, 0, Z1 - 1});
    for (float x = X0 + 24; x < -519; x += 24) post.push_back({x, 0, Z1 - 1});
    for (size_t i = 0; i < post.size(); i++) {
      vec3 a = post[i];
      m.st = S(0x4a5a52, M_METAL, .6f);
      m.cyl({a.x, CURB, a.z}, {a.x, H, a.z}, .42f, .2f, fine ? 8 : 4, false);
      if (fine) solid(SOL_CYL, a, {.42f, 0, .42f}, 0, 0, H, H, SF_METAL, true);
      if (i + 1 < post.size()) {
        vec3 b = post[i + 1];
        float L = len(b - a);
        const float lo = a.z < 774 && b.z > 774 ? 16 : CURB;
        m.st = S(0x5a6a62, M_FENCE);
        m.quadUV({a.x, lo, a.z}, {b.x, lo, b.z}, {b.x, H, b.z}, {a.x, H, a.z}, {0, 0, L * .5f, (H - lo) * .5f});
        if (fine) solid(SOL_BOX, (a + b) * .5f, {L * .5f, 0, .05f}, atan2f(b.z - a.z, b.x - a.x), lo, H, H, SF_METAL, true);
        m.st = S(0x4a5a52, M_METAL, .6f);
        m.cyl({a.x, H - .1f, a.z}, {b.x, H - .1f, b.z}, .06f, .06f, 4, false);
      }
    }
    landing(-702, 781, 80, fine);
    if (!fine) return;
    for (int f = 1; f < 4; f++) solidBox({-516, CURB + f * 3.3f - .3f, ZB}, {-504, CURB + f * 3.3f, Z1 - 3}, SF_CONCRETE);
    solidBox({-504, 0, ZB}, {-494, CURB + 13.2f, Z1 - 3}, SF_CONCRETE);
    kicker(-684, 781, PI, 6, 3.4f, 2.6f, CURB);
    docks({-494, CURB, Z1 - 10}, {0, 0, -1}, {1, 0, 0}, 12, 2, 4, 3);
    lamps(-486, Z0 + 6, Z1 - 4, 18);
  }
  void lamps(float x, float z0, float z1, float step, float yaw = 0) {
    for (float z = z0; z < z1; z += step) prop(PR_LAMP, {x, 0, z}, yaw);
  }
  void heliport(bool fine) {
    pier(-566, SHORE_W, 926, 966, fine, S(0x8c867a, M_SIDEWALK, .9f));
    MB m = mb();
    for (float x : {-502.f, -525.f, -548.f}) {
      m.st = S(0x55585a, M_ASPHALT, .9f);
      m.quad({x - 9, CURB + .01f, 957}, {x + 9, CURB + .01f, 957}, {x + 9, CURB + .01f, 939}, {x - 9, CURB + .01f, 939});
      m.st = S(0xe8b01a, M_PAINT, .7f);
      const int N = fine ? 32 : 12;
      for (int i = 0; i < N; i++) {
        float a = TAU * i / N, b = TAU * (i + 1) / N;
        m.quad({x + cosf(a) * 7.6f, CURB + .02f, 948 + sinf(a) * 7.6f}, {x + cosf(b) * 7.6f, CURB + .02f, 948 + sinf(b) * 7.6f},
               {x + cosf(b) * 7, CURB + .02f, 948 + sinf(b) * 7}, {x + cosf(a) * 7, CURB + .02f, 948 + sinf(a) * 7});
      }
      m.st = S(0xf0ece2, M_PAINT, .7f);
      for (float s : {-1.6f, 1.6f})
        m.quad({x + s - .35f, CURB + .02f, 950.6f}, {x + s + .35f, CURB + .02f, 950.6f}, {x + s + .35f, CURB + .02f, 945.4f},
               {x + s - .35f, CURB + .02f, 945.4f});
      m.quad({x - 1.6f, CURB + .02f, 948.35f}, {x + 1.6f, CURB + .02f, 948.35f}, {x + 1.6f, CURB + .02f, 947.65f}, {x - 1.6f, CURB + .02f, 947.65f});
    }
    helicopter({-525, CURB + .02f, 948}, -.6f, 0x1f4a8a, 0xf2efe8, fine);
    helicopter({-548, CURB + .02f, 948}, 2.6f, 0xc22a2a, 0xf2efe8, fine);
    m.st = S(0xd8d4c8, M_PLAIN, .7f);
    m.bbox({-498, CURB, 928.5f}, {-482, CURB + 4, 935}, 4);
    m.st = S(0x2f5f86, M_PLAIN, .6f);
    m.bbox({-498.4f, CURB + 4, 928.1f}, {-481.6f, CURB + 4.5f, 935.4f}, 4);
    panes({-498, CURB, 935}, {1, 0, 0}, {0, 0, 1}, 16, 5, 1, 2.6f, 1.6f, 1, 3, 71);
    say(9, {-497, CURB + 3.0f, 935.1f}, {12, 0, 0}, 1.0f, .2f);
    m.st = S(0xe8641c, M_CLOTH, .8f);
    m.cyl({-560, 6.4f, 929}, {-557.4f, 6.1f, 929.6f}, .34f, .16f, 10, false);
    m.st = S(0xd8d8d2, M_METAL);
    m.cyl({-560, CURB, 929}, {-560, 6.6f, 929}, .06f, .05f, 6, false);
    if (fine) {
      solidBox({-498, 0, 928.5f}, {-482, CURB + 4, 935}, SF_CONCRETE);
      fence({-481, CURB, 936}, {-481, CURB, 954}, 2.2f);
      for (float x : {-560.f, -536.f, -513.f})
        for (float z : {927.2f, 964.8f}) {
          m.st = S(0x50b0ff, M_GLOW, .5f, .5f);
          m.cyl({x, CURB + .3f, z}, {x, CURB + .55f, z}, .1f, .07f, 8);
        }
      prop(PR_CONE, {-512, CURB, 944});
      prop(PR_CONE, {-512, CURB, 952});
    }
  }
  void ventTower(vec3 c, bool fine) {
    MB m = mb();
    m.st = S(0xa8895e, M_BRICK, .9f, 0, .6f);
    m.bbox({c.x - 9, 0, c.z - 10}, {c.x + 9, 30, c.z + 10}, 12);
    m.bbox({c.x - 6.5f, 30, c.z - 7.5f}, {c.x + 6.5f, 38, c.z + 7.5f}, 4);
    m.st = S(0xb0a690, M_STONE, .9f, 0, .7f);
    m.bbox({c.x - 11, RIVERBED, c.z - 12}, {c.x + 11, .8f, c.z + 12});
    m.st = S(0xc8bfa8, M_STONE, .8f, 0, 1);
    m.bbox({c.x - 9.3f, 29, c.z - 10.3f}, {c.x + 9.3f, 30.2f, c.z + 10.3f});
    m.st = S(0x1c1f22, M_CORRUGATE, .8f);
    for (float s : {-1.f, 1.f})
      for (float q : {-5.f, 0.f, 5.f}) {
        m.box({c.x + s * 9.02f, 17, c.z + q * 1.2f}, {.05f, 9, 1.5f}, 12);
        m.box({c.x + q, 17, c.z + s * 10.02f}, {1.4f, 9, .05f}, 12);
      }
    if (fine) {
      solidBox({c.x - 11, RIVERBED, c.z - 12}, {c.x + 11, .8f, c.z + 12}, SF_CONCRETE);
      solidBox({c.x - 9, .8f, c.z - 10}, {c.x + 9, 30, c.z + 10}, SF_BRICK);
      solidBox({c.x - 6.5f, 30, c.z - 7.5f}, {c.x + 6.5f, 38, c.z + 7.5f}, SF_BRICK);
      ladder({c.x, WATER_Y, c.z + 12}, PI / 2, .8f - WATER_Y);
    }
  }
  // What stands on or lies at each stretch of the river front. n: the street at its southern end.
  void piers(int n, bool fine) {
    MB m = mb();
    const Finish deck = S(0x8c867a, M_SIDEWALK, .9f), plank = S(0x7a6a56, M_WOOD, .9f, 0, .5f);
    Rng r(n * 91 + 7);
    switch (n) {
      case 59: {  // rusting float-bridge gantry of the old rail yard
        m.st = S(0x5a3a2c, M_METAL, .8f);
        for (float z : {-968.f, -946.f}) {
          for (float x : {-484.f, -498.f})
            for (float q : {-3.f, 3.f}) {
              m.bbox({x - .3f, RIVERBED, z + q - .3f}, {x + .3f, 17, z + q + .3f}, 12);
              if (fine) solidBox({x - .3f, RIVERBED, z + q - .3f}, {x + .3f, 17, z + q + .3f}, SF_METAL);
            }
          for (float y : {5.f, 11.f, 17.f}) {
            strut(m, {-484, y, z - 3}, {-484, y, z + 3}, .3f, .4f);
            strut(m, {-498, y, z - 3}, {-498, y, z + 3}, .3f, .4f);
            for (float q : {-3.f, 3.f}) {
              strut(m, {-484, y, z + q}, {-498, y, z + q}, .3f, .4f);
              if (y > 6) {
                strut(m, {-484, y - 6, z + q}, {-498, y, z + q}, .2f, .2f);
                strut(m, {-498, y - 6, z + q}, {-484, y, z + q}, .2f, .2f);
              }
            }
          }
          m.bbox({-501, 17, z - 4.5f}, {-481, 20.5f, z + 4.5f});
        }
        strut(m, {-491, 15.5f, -968}, {-491, 15.5f, -946}, 1.2f, 2);
        say(10, {-480.9f, 17.6f, -950}, {0, 0, -14.4f}, 2.2f);
        indRailSpur({-480, CURB, -957}, {-498, CURB, -957}, fine, 0, 59);
        stumps(-590, -506, -964, -942, 59, fine);
        break;
      }
      case 58:
        pier(-606, SHORE_W, -902, -866, fine, deck);
        shed(-600, -490, -898, -874, CURB, 9, 0x5f7a6a, 0x4a4f4c, fine);
        say(11, {-489.9f, 6.2f, -876}, {0, 0, -20}, 1.9f, .1f);
        indHarborBeacon({-603, CURB, -898}, false, fine);
        if (fine) {
          docks({-490, CURB, -875}, {0, 0, -1}, {1, 0, 0}, 22, 3, 4.6f, 4.6f, 2);
          prop(PR_DUMPSTER, {-484, CURB, -870});
          indHighMastLight({-488, CURB, -899}, 14.f, true);
          indQuayEdge({-604, CURB, -867}, {-484, CURB, -867}, CURB, true, false);
        }
        break;
      case 57:
        stumps(-560, -512, -826, -812, 57, fine);
        break;
      case 55:
        pier(-700, SHORE_W, -676, -618, fine, deck);
        shed(-642, -514, -672, -624, CURB, 11, 0xb8b0a0, 0x4a5a66, fine);
        say(12, {-513.9f, 7.4f, -627}, {0, 0, -42}, 2.6f, .1f);
        // Reusable container gantry & maritime beacon on outer Pier 55 cargo apron (keeps x=-505 box trucks clear)
        indYardCrane({-668, CURB, -647}, 18.f, 13.f, true, 0xc8641e, fine);
        indHarborBeacon({-696, CURB, -672}, true, fine);
        {
          static const unsigned pc[] = {0x1f4a7a, 0x8a2c22, 0x2a6a4a, 0xc8761c};
          for (int i = 0; i < 2; i++)
            for (float cz : {-654.f, -642.f}) {
              float cx = -682.f + i * 14.f;
              container(m, {cx, CURB, cz}, true, pc[(i + (cz > -648 ? 2 : 0)) & 3], i);
              if (fine) solidBox({cx, CURB, cz}, {cx + 12.2f, CURB + 2.61f, cz + 2.44f}, SF_METAL);
            }
        }
        if (fine) {
          docks({-514, CURB, -626}, {0, 0, -1}, {1, 0, 0}, 44, 6, 5, 5, 0);
          indHighMastLight({-694, CURB, -622}, 15.f, true);
          indQuayEdge({-698, CURB, -620}, {-516, CURB, -620}, CURB, true, false);
        }
        break;
      case 53:
        stumps(-600, -512, -520, -500, 53, fine);
        break;
      case 51:
        liner(fine);
        break;
      case 50:
        terminal(fine);
        break;
      case 48:
        pier(-556, SHORE_W, -140, -124, fine, plank);
        m.st = S(0xa03a2c, M_BRICK, .9f, 0, .6f);
        m.bbox({-512, CURB, -139}, {-484, 8.5f, -127}, 4);
        m.st = S(0xf0ece2, M_STONE, .8f, 0, 1);
        m.bbox({-512.4f, 8.3f, -139.4f}, {-483.6f, 9, -126.6f});
        m.bbox({-496, 9, -136}, {-491, 13.5f, -131}, 4);
        m.st = S(0x3c4a52, M_METAL, .5f);
        lathe(m, {-493.5f, 13.5f, -133.5f}, {0, 1, 0}, {{3.4f, 0}, {2.2f, 1.6f}, {.05f, 3.4f}}, 8);
        panes({-512, CURB, -127}, {1, 0, 0}, {0, 0, 1}, 28, 7, 2, 1.5f, 1.9f, 1.2f, 3.8f, 48);
        say(13, {-483.9f, 5.8f, -127.6f}, {0, 0, -11}, 1.1f, .1f);
        tourBoat({-486, 0, -117}, PI, 36, 8, 1, 0xb01c1c, 0xb01c1c, 14, fine);
        if (fine) {
          solidBox({-512, 0, -139}, {-484, 9, -127}, SF_BRICK);
          docks({-484, CURB, -128}, {0, 0, -1}, {1, 0, 0}, 10, 2, 3.8f, 4);
          m.st = S(0xd8d4c8, M_METAL, .4f);
          for (float x : {-505.f, -516.f}) m.cyl({x, 2.6f, -117}, {x - 1.4f, 3.7f, -117}, .12f, .08f, 8);
        }
        break;
      case 47:
        m.st = S(0xa8a294, M_PAVER, .9f);
        m.quad({SHORE_W, CURB + .01f, -8}, {KERB12 - 7, CURB + .01f, -8}, {KERB12 - 7, CURB + .01f, -60}, {SHORE_W, CURB + .01f, -60});
        stumps(-600, -484, -64, -50, 47, fine);
        if (fine) {
          jet({-468, CURB, -34}, .8f, 1, true);
          helicopter({-468, CURB, -16}, 2.4f, 0x5a6a4c, 0x4c5a40, true);
          m.st = S(0x2a2c30, M_METAL);
          say(15, {-460.6f, 1, -25}, {0, 0, -5}, 1.1f);
          m.box({-460.7f, .9f, -27.5f}, {.06f, .9f, 2.6f});
        }
        break;
      case 46:
        pier(-700, SHORE_W, 2, 23, fine, deck);
        carrier(fine);
        landing(-736, 46, 76, fine);
        break;
      case 45:
        submarine({-492, 0, 84}, fine);
        m.st = S(0x5a4038, M_METAL, .8f);
        m.bbox({-566, WATER_Y - 1, 98}, {-484, .3f, 128}, 4);
        if (fine) {
          solidBox({-566, RIVERBED, 98}, {-484, .3f, 128}, SF_METAL);
          ladder({-540, WATER_Y, 128}, PI / 2, .3f - WATER_Y);
        }
        airliner({-527, .3f, 113}, PI, fine);
        m.st = S(0x9a958a, M_METAL, .7f);
        m.bbox({-484.2f, .2f, 109}, {-477.8f, .36f, 113});
        if (fine) solidBox({-484.2f, -1, 109}, {-477.8f, .36f, 113}, SF_METAL, true);
        break;
      case 44: {  // the green pier
        pier(-650, SHORE_W, 168, 214, fine, S(0xb4a68e, M_PAVER, .9f));
        lawn(-640, -496, 174, 187, CURB + .16f);
        lawn(-640, -496, 194, 208, CURB + .16f);
        m.st = S(0x9a938a, M_STONE, .8f, 0, 1);
        for (vec2 z : {vec2{174, 187}, vec2{194, 208}}) {
          m.bbox({-640.3f, CURB, z.x - .3f}, {-495.7f, CURB + .15f, z.y + .3f}, 4);
          if (fine) {
            solidBox({-640.3f, CURB, z.x - .3f}, {-495.7f, CURB + .16f, z.y + .3f}, SF_GRASS);
            rail({{-640, CURB + .17f, z.x - .3f}, {-496, CURB + .17f, z.x - .3f}}, SF_CONCRETE, "Lawn Curb");
            rail({{-640, CURB + .17f, z.y + .3f}, {-496, CURB + .17f, z.y + .3f}}, SF_CONCRETE, "Lawn Curb");
          }
        }
        for (int i = 0; i < (fine ? 26 : 14); i++) {
          float x = -632 + r.f() * 128, z = r.chance(.5f) ? r.r(176, 185) : r.r(196, 206);
          grove(x, CURB + .15f, z, r.r(5.5f, 8.5f), fall(r), 440 + i, fine);
        }
        for (float x : {-560.f, -600.f}) {
          m.st = S(0xf2efe8, M_CLOTH, .7f);
          vec3 top{x, 9, 191};
          for (int k = 0; k < 6; k++) {
            float a = TAU * k / 6, b = TAU * (k + 1) / 6;
            vec3 p{x + cosf(a) * 7, 3.6f + (k & 1) * .9f, 191 + sinf(a) * 7}, q{x + cosf(b) * 7, 3.6f + ((k + 1) & 1) * .9f, 191 + sinf(b) * 7};
            m.quad(p, q, top, top);
            if (fine) m.cyl({p.x, 0, p.z}, p, .06f, .06f, 6, false);
          }
          m.st = S(0x8c9296, M_METAL);
          m.cyl({x, 0, 191}, {x, 9.4f, 191}, .14f, .1f, 8, false);
        }
        if (fine) {
          for (float x = -632; x < -500; x += 13) {
            prop(PR_BENCH, {x, 0, 189.2f}, 0);
            prop(PR_BENCH, {x + 6, 0, 191.8f}, PI);
          }
          for (float x = -640; x < -490; x += 26) prop(PR_LAMP, {x, 0, 190.5f}, 0);
          pipeRail({-649, 1.05f, 170}, {-649, 1.05f, 212}, .04f, S(0x9aa0a2, M_METAL, .3f, 0, .9f), "Pier Railing", 2.4f);
        }
        // Manhattan Hudson Boat Basin: floating wooden marina dock + gangway ramp from 12th Ave promenade
        {
          const float dockY = -1.25f;
          const Finish wd = S(0x7c6448, M_WOOD, .88f);
          m.st = wd;
          m.bbox({-562, dockY - .35f, 148}, {-484, dockY, 154}, 4);
          if (fine) {
            solidBox({-562, RIVERBED, 148}, {-484, dockY, 154}, SF_WOOD);
            // Floating dock pontoons & timber pilings
            m.st = S(0x3a322a, M_WOOD, .92f);
            for (float px = -560; px <= -486; px += 12)
              for (float pz : {148.3f, 153.7f}) m.cyl({px, WATER_Y - 1.2f, pz}, {px, dockY, pz}, .18f, .16f, 6, false);
          }
          // Timber entrance arch at 12th Ave promenade (SHORE_W = -478, z = 151)
          m.st = S(0x4a3c30, M_WOOD, .88f);
          for (float sz : {148.2f, 153.8f}) {
            m.cyl({SHORE_W + .4f, CURB, sz}, {SHORE_W + .4f, CURB + 3.4f, sz}, .16f, .14f, 6, false);
            if (fine) solidBox({SHORE_W + .2f, CURB, sz - .2f}, {SHORE_W + .6f, CURB + 3.4f, sz + .2f}, SF_WOOD);
          }
          m.bbox({SHORE_W + .15f, CURB + 3.2f, 147.8f}, {SHORE_W + .65f, CURB + 3.75f, 154.2f});
          sign({SHORE_W + .70f, CURB + 3.25f, 153.8f}, {0, 0, -5.6f}, {0, .48f, 0}, tTown[25], .3f);
          if (fine) {
            // Walkable gangway ramp down from 12th Ave promenade to the floating dock
            slope({SHORE_W + .4f, CURB, 151}, {-485.f, dockY, 151}, 2.4f, .4f, .02f, SF_WOOD);
            slope({-485.f, dockY, 151}, {SHORE_W + .4f, CURB, 151}, 2.4f, .3f, .02f, SF_WOOD);
            m.st = wd;
            m.quad({SHORE_W + .4f, CURB + .02f, 148.8f}, {SHORE_W + .4f, CURB + .02f, 153.2f}, {-485.f, dockY + .02f, 153.2f},
                   {-485.f, dockY + .02f, 148.8f});
            // Mooring pilings & warm marina bollard lights along the floating dock
            for (int i = 0; i < 11; i++) {
              float px = -558.f + i * 7.2f;
              m.st = S(0x4a3c30, M_WOOD, .9f);
              for (float s : {-1.f, 1.f}) m.cyl({px, dockY, 151 + s * 2.82f}, {px, dockY + .76f, 151 + s * 2.82f}, .11f, .10f, 6, false);
              if (i % 3 == 1) {
                m.st = S(0xffe0a8, M_GLOW, .3f, .65f);
                m.ball({px, dockY + .84f, 151}, {.08f, .10f, .08f}, 6, 4);
                lights.push_back({{px, dockY + 1.0f, 151}, {1.f, .82f, .52f}, 11.f, 1.4f});
              }
            }
          }
        }
        break;
      }
      case 43:
        pier(-590, SHORE_W, 262, 274, fine, plank);
        tourBoat({-486, 0, 251}, PI, 52, 11, 2, 0xf2efe8, 0x2a7a4a, 16, fine);
        tourBoat({-490, 0, 285}, PI, 46, 10, 2, 0xf2efe8, 0x2a7a4a, 16, fine);
        m.st = S(0x2a7a4a, M_PLAIN, .6f);
        m.bbox({-476, CURB, 262}, {-466, 4, 272}, 4);
        m.st = S(0xf2efe8, M_PLAIN, .6f);
        m.bbox({-476.6f, 4, 261.4f}, {-465.4f, 5.4f, 272.6f});
        say(16, {-465.3f, 4.1f, 272}, {0, 0, -10}, 1.15f, .3f);
        if (fine) {
          solidBox({-476, 0, 262}, {-466, 5.4f, 272}, SF_WOOD);
          panes({-466, CURB, 272}, {0, 0, -1}, {1, 0, 0}, 10, 4, 1, 1.7f, 1.3f, 1.1f, 3, 43);
          prop(PR_HOTDOG, {-461, CURB, 278}, 0);
          for (int i = 0; i < 5; i++) prop(PR_BENCH, {-470, CURB, 281.f + i * 3}, PI / 2);
        }
        break;
      case 42:
        pier(-560, SHORE_W, 320, 331, fine, plank);
        tourBoat({-486, 0, 342}, PI, 40, 9, 2, 0xf2efe8, 0x2a7a4a, 16, fine);
        tourBoat({-486, 0, 310}, PI, 30, 7, 1, 0x1f3f7a, 0xf2c21a, -1, fine);
        break;
      case 41:
        pier(-520, SHORE_W, 414, 424, fine, plank);
        m.st = S(0x6b4a2a, M_WOOD, .8f);
        m.bbox({-560, -1, 402}, {-524, 6.5f, 436}, 4);
        m.st = S(0x2a4a5a, M_ROOF, .8f);
        m.quad({-561, 6.4f, 437}, {-523, 6.4f, 437}, {-528, 10, 419}, {-556, 10, 419});
        m.quad({-523, 6.4f, 401}, {-561, 6.4f, 401}, {-556, 10, 419}, {-528, 10, 419});
        m.quad({-523, 6.4f, 437}, {-523, 6.4f, 401}, {-528, 10, 419}, {-528, 10, 419});
        m.quad({-561, 6.4f, 401}, {-561, 6.4f, 437}, {-556, 10, 419}, {-556, 10, 419});
        panes({-524, 0, 436}, {0, 0, -1}, {1, 0, 0}, 34, 9, 2, 2.4f, 1.6f, .9f, 3, 41);
        panes({-560, 0, 436}, {1, 0, 0}, {0, 0, 1}, 36, 9, 2, 2.4f, 1.6f, .9f, 3, 42);
        say(17, {-523.5f, 6.8f, 428}, {0, 0, -18}, 1.7f, .4f);
        m.st = S(0x7a6a56, M_WOOD);
        m.bbox({-524, -.4f, 415}, {-519, CURB, 423}, 4);
        if (fine) {
          solidBox({-561, RIVERBED, 401}, {-524, 6.5f, 437}, SF_WOOD);
          solidBox({-524, RIVERBED, 415}, {-519, CURB, 423}, SF_WOOD);
          stringLights({-478, 3.4f, 414.5f}, {-520, 3.4f, 414.5f}, .7f);
          stringLights({-478, 3.4f, 423.5f}, {-520, 3.4f, 423.5f}, .7f);
        }
        break;
      case 40:
        pier(-540, SHORE_W, 466, 524, fine, deck);
        m.st = S(0xb8c4c4, M_CURTAIN, .2f, 0, .25f);
        m.bbox({-530, CURB, 474}, {-486, 9, 516}, 12);
        m.st = S(0xd8dcdc, M_METAL, .5f, 0, .5f);
        patch(m, fine ? 14 : 6, 1, [](float u, float v) { return vec3{lerp(-533, -484, v), 9 + 5.f * sinf(u * PI), lerp(471, 519, u)}; });
        m.quad({-484, 9, 519}, {-484, 9, 471}, {-484, 13, 487}, {-484, 13, 503});
        say(18, {-483.8f, 9.4f, 509}, {0, 0, -28}, 2.0f, .3f);
        tourBoat({-544, 0, 480}, PI, 30, 9, 2, 0xf2efe8, 0x1f3f8a, 19, fine);
        tourBoat({-544, 0, 508}, PI, 30, 9, 2, 0xf2efe8, 0x1f3f8a, 19, fine);
        if (fine) {
          solidBox({-530, 0, 474}, {-486, 9, 516}, SF_CONCRETE);
          solidBox({-533, 8.6f, 485}, {-484, 13.7f, 505}, SF_METAL);
          for (float s : {-1.f, 1.f}) solid(SOL_WEDGE, {-508.5f, 0, 495 + s * 17}, {7, 0, 24.5f}, -s * PI / 2, 8.6f, 9, 13.4f, SF_METAL);
          docks({-486, CURB, 508}, {0, 0, -1}, {1, 0, 0}, 26, 4, 4, 3);
          prop(PR_SHELTER, {-456, CURB, 495}, PI / 2);
        }
        break;
      case 39:
        ventTower({-524, 0, 574}, fine);
        break;
      case 38: {  // the tow pound
        pier(-630, SHORE_W, 618, 676, fine, S(0x55555a, M_ASPHALT, .9f));
        shed(-506, -486, 646, 672, CURB, 5.5f, 0x8a8f94, 0x3c4246, fine, true);
        say(20, {-485.9f, 3.9f, 670}, {0, 0, -22}, 1.4f, .1f);
        if (fine) {
          fence({-480, CURB, 619}, {-480, CURB, 628}, 2.6f);
          fence({-480, CURB, 640}, {-480, CURB, 675}, 2.6f);
          m.st = S(0xf2c21a, M_METAL, .5f);
          strut(m, {-480, 1.1f, 628.4f}, {-480, 1.1f, 633}, .1f, .12f);
          for (float x : {-610.f, -570.f, -530.f}) prop(PR_LAMP, {x, 0, 634}, PI / 2);
          indHighMastLight({-626, CURB, 622}, 15.f, true);
          indHighMastLight({-626, CURB, 672}, 15.f, true);
          indQuayEdge({-629, CURB, 620}, {-629, CURB, 674}, CURB, true, false);
        }
        break;
      }
      case 37:
        stumps(-620, -486, 706, 736, 37, fine);
        break;
      case 36:
        drivingRange(fine);
        break;
      case 35:
        stumps(-560, -486, 868, 886, 35, fine);
        break;
      case 34:
        heliport(fine);
        break;
      case 33:
        pier(-600, SHORE_W, 1000, 1050, fine, deck);
        shed(-592, -496, 1005, 1045, CURB, 10, 0x8a5a44, 0x4a4540, fine);
        say(21, {-495.9f, 7, 1042}, {0, 0, -34}, 2.0f, .1f);
        if (fine) docks({-496, CURB, 1044}, {0, 0, -1}, {1, 0, 0}, 38, 5, 5, 4.6f, 1);
        break;
      case 63: {  // 63rd St Riverside Pier & historic rusted rail-transfer gantry
        const float sx = westShoreX(-1222.f);
        pier(-668.f, sx + 2.f, -1240.f, -1204.f, fine, S(0x7c6e5c, M_WOOD, .9f, 0, .5f));
        MB q = mb();
        // Rusted riveted steel transfer gantry near outer end (69th St Transfer Bridge homage)
        const float gx0 = -654.f, gx1 = -626.f, gz0 = -1233.f, gz1 = -1211.f;
        q.st = S(0x5c3e30, M_METAL, .78f);
        for (float x : {gx0, gx1})
          for (float z : {gz0, gz1}) {
            q.bbox({x - .45f, CURB, z - .45f}, {x + .45f, CURB + 15.f, z + .45f});
            if (fine) solidBox({x - .45f, CURB, z - .45f}, {x + .45f, CURB + 15.f, z + .45f}, SF_METAL);
          }
        for (float z : {gz0, gz1}) {
          strut(q, {gx0, CURB + 14.2f, z}, {gx1, CURB + 14.2f, z}, .65f, 1.1f);
          strut(q, {gx0, CURB + 7.5f, z}, {gx1, CURB + 14.2f, z}, .3f, .3f);
          strut(q, {gx0, CURB + 14.2f, z}, {gx1, CURB + 7.5f, z}, .3f, .3f);
        }
        for (float x : {gx0, gx1}) strut(q, {x, CURB + 14.2f, gz0}, {x, CURB + 14.2f, gz1}, .65f, 1.1f);
        if (fine) {
          for (float x = -660.f; x < sx - 8.f; x += 22.f) {
            prop(PR_BENCH, {x, CURB, -1236.f}, PI);
            prop(PR_LAMP, {x + 9.f, CURB, -1208.f}, PI / 2);
          }
          prop(PR_BINOCULARS, {-664.f, CURB, -1222.f}, PI);
          ladder({-668.f, WATER_Y, -1222.f}, PI, CURB - WATER_Y);
        }
        break;
      }
      default:
        break;
    }
  }
  // Stretches of a tile where the railing is left open: z ranges.
  static std::vector<vec2> openings(int n) {
    switch (n) {
      case 63:
        return {{-1240, -1204}};
      case 58:
        return {{-902, -866}};
      case 55:
        return {{-676, -618}};
      case 57:
      case 56:
        return {{-778, -742}};
      case 52:
      case 51:
        return {{-388, -372}, {-314, -232}};
      case 50:
        return {{-314, -232}};
      case 48:
        return {{-140, -124}};
      case 46:
        return {{2, 23}};
      case 45:
        return {{108, 114}, {147, 155}};
      case 44:
        return {{147, 155}, {168, 214}};
      case 43:
        return {{262, 274}};
      case 42:
        return {{320, 331}, {AIRFIELD[0].z - 6, AIRFIELD[0].z + 6}};
      case 41:
        return {{414, 424}};
      case 40:
        return {{466, 524}};
      case 38:
        return {{618, 676}};
      case 36:
        return {{772, 830}};
      case 34:
        return {{926, 966}};
      case 33:
        return {{1000, 1050}};
      default:
        return {};
    }
  }
  void shore(int n, bool fine) {
    const float za = stZ(n + 1), zb = stZ(n), xe = avX(A12), xk = KERB12;
    MB m = mb();
    roads(xk, xe, za, zb);
    Rng r(n * 37 + 1);
    auto rows = [&](float a, float b, auto &&fn) {
      std::vector<vec2> g = openings(n);
      float z = a;
      std::sort(g.begin(), g.end(), [](vec2 p, vec2 q) { return p.x < q.x; });
      for (vec2 q : g) {
        if (q.y <= a || q.x >= b) continue;
        if (q.x > z) fn(z, q.x);
        z = std::max(z, q.y);
      }
      if (z < b) fn(z, b);
    };
    const float RZ = RAMP_FOOT.z, G = RAMP_HW + 1.6f;
    auto pad = [&](float a, float b) {
      if (b - a < .1f) return;
      const float step = n >= 60 ? 9.5f : (b - a);
      for (float z = a; z < b - .01f; z += step) {
        float zn = std::min(b, z + step);
        float xa = westShoreX(z), xb = westShoreX(zn);
        Poly q = {{xa, z}, {xk, z}, {xk, zn}, {xb, zn}};
        padPoly(q, CURB, S(0xb4aca0, M_SIDEWALK, .9f), S(0xa09a92, M_STONE, .8f, 0, 1), CURB);
        if (fine) solidPoly(q, RIVERBED, CURB, SF_CONCRETE);
        m.st = S(0x7c766a, M_STONE, .95f, 0, .6f);
        m.quad({xa, RIVERBED, z}, {xb, RIVERBED, zn}, {xb, 0, zn}, {xa, 0, z});  // the slab's own side covers the kerb
        if (n >= 60) {
          float xm = std::max(xa, xb) + 3.5f;
          if (xm < bikeX((z + zn) * .5f) - 2.6f) lawn(xm, bikeX((z + zn) * .5f) - 2.6f, z, zn, CURB + .02f);
          if (fine && std::none_of(openings(n).begin(), openings(n).end(), [&](vec2 o) { return zn > o.x && z < o.y; })) {
            for (float rz = z + 1.f; rz < zn; rz += 2.2f) {
              float s = r.r(.55f, 1.15f);
              m.st = S(rgb(0x726a60) * r.r(.75f, 1.15f), M_ROCK, .95f);
              m.ball({westShoreX(rz) - r.r(.3f, 1.5f), WATER_Y + r.r(-.3f, .8f), rz}, {s, s * .65f, s}, 6, 4);
            }
          }
        }
      }
    };
    if (RZ > za && RZ - G < zb) {
      pad(za, RZ - G);
    } else if (RZ + G > za && RZ < zb)
      pad(RZ + G, zb);
    else
      pad(za, zb);
    if (fabsf(RZ - za) < 9 || fabsf(RZ - zb) < 9) {
      float a = std::max(za, RZ - G), b = std::min(zb, RZ + G);
      roads(SHORE_W, xk, a, b);
      m.st = S(0x7c766a, M_STONE, .95f, 0, .6f);
      m.quad({SHORE_W, RIVERBED, a}, {SHORE_W, RIVERBED, b}, {SHORE_W, 0, b}, {SHORE_W, 0, a});
      if (fine) solidBox({SHORE_W, RIVERBED, a}, {SHORE_W + 3, 0, b}, SF_ASPHALT);
    }
    std::vector<vec3> bp;
    for (float z = za; z <= zb + .1f; z += 4) bp.push_back({bikeX(z), 0, z});
    Way bw(bp);
    ribbon(bw, 0, bp.size() - 1, -2, 2, CURB + .006f, S(0x46484a, M_ASPHALT, .9f));
    if (fine) stripe(bw, 0, bw.len_, 0, .1f, 0xd8a81c, 1.5f, 1.5f, CURB + .014f);
    const std::vector<vec2> gates = openings(n);
    bool free_ = !(zb > BR_Z - 62 && za < BR_Z + 62) && n != 47 && n != 40 && n != 43;
    float ga = za + stHW(n + 1) + 6, gb = zb - stHW(n) - 6;
    if (n == 51) ga += 8;
    if (n == 52) gb -= 8;
    if (free_) {
      lawn(-465, -460, ga, gb, CURB + .02f);
      for (float z = ga + 5; z < gb - 3; z += fine ? 9.f : 14.f)
        if (std::none_of(gates.begin(), gates.end(), [&](vec2 q) { return z > q.x - 1 && z < q.y + 1 && q.y - q.x < 100; }))
          grove(-462.5f, CURB, z + r.r(-1, 1), r.r(6, 8.5f), fall(r), n * 100 + (int)z, fine);
    }
    // median: a low granite trough down the middle of the avenue
    const float ma = za + stHW(n + 1) + 9, mb_ = zb - stHW(n) - 9;
    std::vector<vec2> med = {{ma, mb_}};
    if (n == 34) med = {{ma, 950}, {973, mb_}};  // open where the jump over the dirt lot comes down
    for (vec2 q : med) {
      m.st = S(0x9a938a, M_STONE, .8f, 0, 1);
      m.bbox({xe - 1.2f, 0, q.x}, {xe + 1.2f, .34f, q.y}, 4);
      m.st = S(0x64763e, M_GRASS, .9f);
      m.quadFacing({xe - .95f, .35f, q.y - .25f}, {xe + .95f, .35f, q.y - .25f}, {xe + .95f, .35f, q.x + .25f}, {xe - .95f, .35f, q.x + .25f}, {0, 1, 0});
    }
    piers(n, fine);
    ramps(za, zb, fine);
    if (!fine) return;
    for (vec2 q : med) {
      solidBox({xe - 1.2f, 0, q.x}, {xe + 1.2f, .34f, q.y}, SF_CONCRETE, true);
      for (float s : {-1.f, 1.f}) rail({{xe + s * 1.2f, .35f, q.x}, {xe + s * 1.2f, .35f, q.y}}, SF_CONCRETE, "Median Curb");
      foliage(m, {xe, .5f, (q.x + q.y) * .5f}, {.7f, .25f, (q.y - q.x) * .5f - 1}, (int)(900 * (q.y - q.x) / (mb_ - ma)), r, .12f, .05f);
      for (float z = q.x + 9; z < q.y - 4; z += 17)
        if (fabsf(z - BR_Z) > 16) grove(xe, .3f, z, 5.6f, fall(r), n * 100 + 50 + (int)z, true);
    }
    line(xk + .5f, ma, xk + .5f, mb_, .1f, 0xe8e4d8);  // the rest of the paint comes with roads()
    // promenade
    rows(za, zb, [&](float a, float b) {
      if (fabsf(a - RZ) < 9) a = std::max(a, RZ + G);
      if (fabsf(b - RZ) < 9) b = std::min(b, RZ - G);
      if (b - a < 2) return;
      const float step = n >= 60 ? 9.5f : (b - a);
      for (float z = a; z < b - .01f; z += step) {
        float zn = std::min(b, z + step);
        tileRun(PR_RIVER_RAIL, {westShoreX(z) + .35f, CURB, z}, {westShoreX(zn) + .35f, CURB, zn}, 2.5f);
      }
    });
    std::vector<vec2> op = openings(n);
    auto blocked = [&](float z, float g) {
      if (fabsf(z - RZ) < 9 + g || fabsf(z - BR_Z) < 21 + g) return true;
      for (vec2 q : op)
        if (z > q.x - g && z < q.y + g) return true;
      return false;
    };
    if (!blocked(za + 30, 1))
      ladder({westShoreX(za + 30), WATER_Y, za + 30}, PI, CURB - WATER_Y);
    else if (!blocked(za + 5, 1))
      ladder({westShoreX(za + 5), WATER_Y, za + 5}, PI, CURB - WATER_Y);
    else if (!blocked(zb - 5, 1))
      ladder({westShoreX(zb - 5), WATER_Y, zb - 5}, PI, CURB - WATER_Y);
    for (float z = za + 9; z < zb - 6; z += 19) {
      if (!blocked(z, 3)) {
        float wx = westShoreX(z);
        prop(PR_BENCH, {wx + 3.4f, CURB, z}, -PI / 2);
        prop(PR_LAMP, {wx + 7.f, 0, z + 6}, PI);
        if (r.chance(.5f)) prop(PR_TRASH, {wx + 4.4f, CURB, z + 2.4f});
        if (n >= 60 && wx < SHORE_W - 10.f) grove(wx + 12.f, CURB, z + 5.f, r.r(6.5f, 9.5f), fall(r), n * 100 + (int)z + 7, true);
      }
      if (fabsf(z + 4 - RZ) > 12 && fabsf(z + 4 - BR_Z) > 14) {
        prop(PR_LAMP, {xk - .6f, 0, z + 4}, 0);
        if (r.chance(.35f)) prop(PR_HYDRANT, {xk - .8f, CURB, z + 9});
      }
    }
    if (float z = za + stHW(n + 1) + 1; fabsf(z - BR_Z) > 16 && fabsf(z - RZ) > 9) {
      prop(PR_SIGNAL, {xk - .5f, 0, z}, 0);
      prop(PR_SIGNPOST, {xk - .7f, CURB, z + 12}, 0);
    }
  }
  void shoreNear(int n) {
    shore(n, true);
    extVignettesIn(VZ_SHORE, SHORE_W - 240, avX(A12), stZ(n + 1), stZ(n), true);
  }
  void shoreFar(int n) {
    shore(n, false);
    extVignettesIn(VZ_SHORE, SHORE_W - 240, avX(A12), stZ(n + 1), stZ(n), false);
  }
  // ---- New Jersey: the land ----  grid terrain, basalt columns, roads and pavements. Each call draws what lies inside one tile.
  struct Rect {
    float x0, x1, z0, z1;
    bool has(float x, float z) const { return x >= x0 && x < x1 && z >= z0 && z < z1; }
    bool meets(float a, float b, float c, float d) const { return a < x1 && b > x0 && c < z1 && d > z0; }
  };
  // Keep the remaining ground disjoint. A small vertical bias still flickers
  // from an aircraft, even when two surfaces look fine at street level.
  static void cutGround(std::vector<Rect> &ground, Rect cut) {
    for (size_t i = ground.size(); i-- > 0;) {
      Rect r = ground[i];
      if (!r.meets(cut.x0, cut.x1, cut.z0, cut.z1)) continue;
      ground[i] = ground.back();
      ground.pop_back();
      if (r.x0 < cut.x0) ground.push_back({r.x0, cut.x0, r.z0, r.z1});
      if (r.x1 > cut.x1) ground.push_back({cut.x1, r.x1, r.z0, r.z1});
      const float a = std::max(r.x0, cut.x0), b = std::min(r.x1, cut.x1);
      if (r.z0 < cut.z0) ground.push_back({a, b, r.z0, cut.z0});
      if (r.z1 > cut.z1) ground.push_back({a, b, cut.z1, r.z1});
    }
  }
  // Smooth-shaded patch of the land itself. nx, nz: cells. skip leaves cells out; tint picks the finish from height and slope.
  void ground_mesh(float x0, float x1, float z0, float z1, int nx, int nz, const std::function<float(float, float)> &h,
                   const std::function<Finish(vec3, vec3)> &tint, const std::function<bool(float, float)> &skip = nullptr) {
    MB m = mb();
    uint32_t b = (uint32_t)mesh.v.size();
    float dx = (x1 - x0) / nx, dz = (z1 - z0) / nz;
    std::vector<float> g((nx + 1) * (nz + 1));
    for (int j = 0; j <= nz; j++)
      for (int i = 0; i <= nx; i++) g[j * (nx + 1) + i] = h(x0 + i * dx, z0 + j * dz);
    auto G = [&](int i, int j) { return g[std::max(0, std::min(nz, j)) * (nx + 1) + std::max(0, std::min(nx, i))]; };
    for (int j = 0; j <= nz; j++)
      for (int i = 0; i <= nx; i++) {
        vec3 p{x0 + i * dx, G(i, j), z0 + j * dz},
            n = norm(vec3{(G(i - 1, j) - G(i + 1, j)) / (dx * (i > 0 && i < nx ? 2 : 1)), 1, (G(i, j - 1) - G(i, j + 1)) / (dz * (j > 0 && j < nz ? 2 : 1))});
        m.st = tint(p, n);
        m.vert(p, n, fabsf(n.y) > .6f ? vec2{p.x, p.z} : vec2{p.z, p.y});
      }
    for (int j = 0; j < nz; j++)
      for (int i = 0; i < nx; i++) {
        if (skip && skip(x0 + (i + .5f) * dx, z0 + (j + .5f) * dz)) continue;
        uint32_t k = b + j * (nx + 1) + i, w = nx + 1;
        m.tri(k, k + w + 1, k + 1);
        m.tri(k, k + w, k + w + 1);
      }
  }
  static Finish earth(vec3 p, vec3 n) {
    float q = landNoise(p.x * .11f, p.z * .11f);
    return n.y < .70f   ? S(rgb(0x6e6258) * (.8f + .4f * q), M_ROCK, .95f)
           : n.y < .86f ? S(rgb(0x7a7048) * (.8f + .4f * q), M_GRASS, .95f)
                        : S(rgb(0x687a40) * (.82f + .36f * q), M_GRASS, .95f);
  }
  static Finish dirt(vec3 p, vec3 n) {
    float q = landNoise(p.x * .15f, p.z * .15f), w = landNoise(p.x * .9f, p.z * .9f);
    int i = (int)(p.x - PIT_X0), j = (int)(p.z - PIT_Z0);
    float r = i >= 0 && j >= 0 && i < NjLand::PX && j < NjLand::PZ ? njLand().rut[j * NjLand::PX + i] : 99;
    if (r < 5.2f && n.y > .5f) return S(lerp(rgb(0x5c4026), rgb(0x7c5a36), smooth(2.6f, 5.2f, r)) * (.86f + .2f * w + .1f * q), M_ROOF, .9f);
    return n.y < .62f && r > 20 ? S(rgb(0x8a7462) * (.75f + .5f * q), M_ROCK, .95f) : S(rgb(0x9e8565) * (.70f + .3f * q + .12f * w), M_ROOF, .95f);
  }  // bare rock only on the walls of the pit, not on banked earth beside the track
  void grass(float x0, float x1, float z0, float z1, float y, unsigned c = 0x687a40) {
    if (x1 - x0 < .05f || z1 - z0 < .05f) return;
    MB m = mb();
    m.st = S(c, M_GRASS, .95f);
    for (float x = x0; x < x1 - .01f; x += 45)
      for (float z = z0; z < z1 - .01f; z += 45) {
        float a = std::min(x1, x + 45), b = std::min(z1, z + 45);
        m.quad({x, y, b}, {a, y, b}, {a, y, z}, {x, y, z});
      }
  }
  // Level ground cut to the tile, in pieces small enough for exact depth.
  void floor_(const Rect &t, const Rect &r, float y, Finish f) {
    MB m = mb();
    m.st = f;
    float x0 = std::max(r.x0, t.x0), x1 = std::min(r.x1, t.x1), z0 = std::max(r.z0, t.z0), z1 = std::min(r.z1, t.z1);
    for (float x = x0; x < x1 - .01f; x += 45)
      for (float z = z0; z < z1 - .01f; z += 45) {
        float a = std::min(x1, x + 45), b = std::min(z1, z + 45);
        m.quad({x, y, b}, {a, y, b}, {a, y, z}, {x, y, z});
      }
  }
  // A sign that stands free above a roof: printed in front, grey sheet metal behind.
  void board(vec3 a, vec3 r, vec3 u, vec4 uv, float emis) {
    sign(a, r, u, uv, emis);
    vec3 n = norm(cross(r, u)) * .1f;
    MB m = mb();
    m.st = S(0x7c8084, M_METAL, .5f);
    m.quad(a + r - n, a - n, a + u - n, a + r + u - n);
    m.quad(a + u, a + r + u, a + r + u - n, a + u - n);
    m.quad(a - n, a, a + u, a + u - n);
    m.quad(a + r, a + r - n, a + r + u - n, a + r + u);
  }
  // The part of a rectangle inside the tile, as a pavement slab with solid and kerb. bed: an inner rectangle with a ground of its own.
  void slabIn(const Rect &t, float x0, float x1, float z0, float z1, float y, Finish top, bool fine, const Rect *bed = nullptr, Finish soil = Finish(),
              bool industrial = false) {
    float a = std::max(x0, t.x0), b = std::min(x1, t.x1), c = std::max(z0, t.z0), d = std::min(z1, t.z1);
    if (b - a < .01f || d - c < .01f) return;
    MB m = mb();
    float lo = y - .1f, hi = y + CURB;
    if (bed) {
      const Rect &q = *bed;
      if (industrial) indPaving(t, q, hi, soil, fine);
      else floor_(t, q, hi, soil);
      floor_(t, {x0, x1, z0, q.z0}, hi, top);
      floor_(t, {x0, x1, q.z1, z1}, hi, top);
      floor_(t, {x0, q.x0, q.z0, q.z1}, hi, top);
      floor_(t, {q.x1, x1, q.z0, q.z1}, hi, top);
    } else
      floor_(t, {x0, x1, z0, z1}, hi, top);
    m.st = S(0xa8a296, M_STONE, .8f, 0, 1);
    if (a == x0) m.quad({a, lo, c}, {a, lo, d}, {a, hi, d}, {a, hi, c});
    if (b == x1) m.quad({b, lo, d}, {b, lo, c}, {b, hi, c}, {b, hi, d});
    if (c == z0) m.quad({b, lo, c}, {a, lo, c}, {a, hi, c}, {b, hi, c});
    if (d == z1) m.quad({a, lo, d}, {b, lo, d}, {b, hi, d}, {a, hi, d});
    if (fine) solidBox({a, y - .5f, c}, {b, hi, d}, SF_CONCRETE);
  }
  // Asphalt with paint. A straight road along x or z on level ground, cut to the tile. gaps: junctions along it, where no lines are drawn.
  void street_(const Rect &t, vec3 a, vec3 b, float hw, const std::vector<float> &gaps, bool fine,
               std::vector<Rect> *ground = nullptr) {
    bool ew = fabsf(b.x - a.x) > fabsf(b.z - a.z);
    float lo = ew ? std::min(a.x, b.x) : std::min(a.z, b.z), hi = ew ? std::max(a.x, b.x) : std::max(a.z, b.z), c = ew ? a.z : a.x, y = a.y,
          t0 = std::max(lo, ew ? t.x0 : t.z0), t1 = std::min(hi, ew ? t.x1 : t.z1), s0 = std::max(c - hw, ew ? t.z0 : t.x0),
          s1 = std::min(c + hw, ew ? t.z1 : t.x1);
    if (t1 - t0 < .01f || s1 - s0 < .01f) return;
    Rect road = ew ? Rect{t0, t1, s0, s1} : Rect{s0, s1, t0, t1};
    if (ground) cutGround(*ground, road);
    floor_(t, road, y, S(0x434345, M_ASPHALT, .9f));
    if (!fine || c < (ew ? t.z0 : t.x0) || c >= (ew ? t.z1 : t.x1)) return;
    auto ln = [&](float o, float q0, float q1, float w, unsigned col) {
      if (q1 - q0 < .05f) return;
      if (ew)
        line(q0, c + o, q1, c + o, w, col, y + .012f);
      else
        line(c + o, q0, c + o, q1, w, col, y + .012f);
    };
    std::vector<float> g = gaps;
    std::sort(g.begin(), g.end());
    float from = lo;
    g.push_back(1e9f);
    for (float q : g) {
      float e = std::min(hi, q - hw - 5.2f), s = std::max(from, t0), f = std::min(e, t1);
      if (hw < 10) {
        ln(-.14f, s, f, .1f, 0xd8a81c);
        ln(.14f, s, f, .1f, 0xd8a81c);
        ln(-hw + .35f, s, f, .09f, 0xe0dccf);
        ln(hw - .35f, s, f, .09f, 0xe0dccf);
      }
      if (q > 1e8f) break;
      for (float sd : {-1.f, 1.f}) {
        float zc = q + sd * (hw + 2.4f);
        if (zc < t0 || zc >= t1 || zc < lo || zc > hi) continue;
        for (float o = -hw + .6f; o < hw; o += 1.15f)
          if (ew)
            line(zc - 1.4f, c + o, zc + 1.4f, c + o, .5f, 0xe0dccf, y + .012f);
          else
            line(c + o, zc - 1.4f, c + o, zc + 1.4f, .5f, 0xe0dccf, y + .012f);
        float st = zc + sd * 2.2f, side = ew ? sd : -sd;
        float u0 = side > 0 ? .3f : -hw + .4f, u1 = side > 0 ? hw - .4f : -.3f;
        if (ew)
          line(st, c + u0, st, c + u1, .35f, 0xe0dccf, y + .012f);
        else
          line(c + u0, st, c + u1, st, .35f, 0xe0dccf, y + .012f);
      }
      from = q + hw + 5.2f;
    }
  }
  // Jersey-side fittings: a wooden pole with cross-arm, transformer and street lamp; wires run to the next one.
  void utility(vec3 p, float yaw, bool lampOn, int seed) {
    MB m = mb();
    m.X = mAt(p, yaw);
    m.st = S(0x5a4632, M_WOOD, .9f, 0, .8f);
    m.cyl({0, -.3f, 0}, {0, 9.4f, 0}, .17f, .12f, 8);
    m.box({0, 8.6f, 0}, {.06f, .07f, 1.15f});
    m.box({0, 7.7f, 0}, {.05f, .06f, .8f});
    m.st = S(0x8a9a94, M_PLAIN, .4f);
    for (float z : {-1.0f, -.45f, .45f, 1.0f}) m.cyl({0, 8.66f, z}, {0, 8.84f, z}, .04f, .03f, 6);
    if (seed % 4 == 0) {
      m.st = S(0x7a8284, M_METAL, .5f);
      m.cyl({.32f, 6.4f, 0}, {.32f, 7.4f, 0}, .24f, .24f, 12);
    }
    if (lampOn) {
      m.st = S(0x8a9092, M_METAL, .5f);
      m.tube({{0, 6.9f, 0}, {.8f, 7.6f, 0}, {1.9f, 7.8f, 0}}, .035f, 6);
      m.box({2.2f, 7.8f, 0}, {.36f, .07f, .15f});
      m.st = S(0xffd8a0, M_GLOW, .5f, .5f);
      m.box({2.24f, 7.72f, 0}, {.26f, .02f, .1f});
      emit.push_back({6, xform(m.X, {2.24f, 7.7f, 0})});
    }
    solid(SOL_CYL, p, {.17f, 0, .17f}, 0, p.y - .3f, p.y + 9, p.y + 9, SF_WOOD, true);
  }
  void poleLine(const Rect &t, vec3 a, vec3 b, float yaw, int seed, const std::vector<float> &gaps) {
    vec3 d = norm(b - a);
    float L = len(b - a), step = 31;
    int n = (int)(L / step);
    vec3 r = yawDir(yaw), s{-r.z, 0, r.x};
    for (int i = 0; i < n; i++) {
      vec3 p = a + d * ((i + .5f) * L / n), q = p + d * (L / n);
      if (!t.has(p.x, p.z)) continue;
      float c = fabsf(d.x) > .5f ? p.x : p.z;
      bool hit = false;
      for (float g : gaps) hit |= fabsf(c - g) < 9;
      if (!hit)
        utility(p, yaw, i % 2 == 0, seed + i);
      else
        continue;
      if (i + 1 < n) {
        float c2 = fabsf(d.x) > .5f ? q.x : q.z;
        bool h2 = false;
        for (float g : gaps) h2 |= fabsf(c2 - g) < 9;
        if (h2) q = q + d * (L / n);
        for (float z : {-1.f, -.45f, .45f, 1.f}) wire(sag(p + s * z + vec3{0, 8.84f, 0}, q + s * z + vec3{0, 8.84f, 0}, .5f, 6), .012f);
        wire(sag(p + vec3{0, 6.6f, 0}, q + vec3{0, 6.6f, 0}, .55f, 6), .03f);
      }
    }
  }

  // ---- cliff and bank ----
  // Upright basalt columns in front of the brink: six-sided posts whose tops step down toward the river.
  void columns(const Rect &t, bool fine) {
    float z0 = std::max(t.z0, NJ_TILE_NORTH), z1 = std::min(t.z1, 1200.f);
    const float step = fine ? 2.3f : 3.9f;
    for (float z = floorf(z0 / step) * step; z < z1; z += step) {
      if (z < z0) continue;
      if (cliffFace(z) < 6) continue;
      int rows = fine ? 3 : 1;
      for (int k = 0; k < rows; k++) {
        uint32_t hs = (uint32_t)((int)(z * 13.7f) * 7919 + k * 104729);
        Rng r((int)(hs & 0x7fffffff));
        float zc = z + r.r(-.5f, .5f), xb = brink(zc), x = xb + .7f + k * 1.55f + r.r(-.3f, .5f), base = terrainY(x + 1.6f, zc) - 1.5f;
        if (fabsf(zc - BR_Z) < 15 && x > BR_X2 - 6) continue;
        float drop = k == 0 ? r.r(.06f, 1.1f) : k == 1 ? r.r(1.5f, 9) : r.r(8, 18), top = NJ_Y - drop - (r.chance(.10f) ? r.r(1, 5) : 0);
        if (top < base + 1.4f) continue;
        if (hitsRoad(x, zc, 1.9f)) continue;
        float R0 = (fine ? 1.35f : 2.3f) * r.r(.85f, 1.15f), a0 = r.r(0, 1), sh = r.r(.72f, 1.12f);
        vec3 c = rgb(r.chance(.25f) ? 0x7a6250 : 0x6f665e) * sh;
        MB m = mb();
        const int N = fine ? 6 : 4;
        Poly p;
        for (int i = 0; i < N; i++) {
          float a = a0 + TAU * i / N;
          p.push_back({x + cosf(a) * R0, zc + sinf(a) * R0});
        }
        for (int i = 0; i < N; i++) {
          vec2 u = p[i], v = p[(i + 1) % N];
          float mx = (u.x + v.x) * .5f - x;
          if (mx < -R0 * .5f && terrainY(x - R0, zc) > top - .1f) continue;  // the cliff behind hides this side, where there is one
          m.st = S(c * (.9f + .2f * r.f()), M_ROCK, .95f);
          m.quadFacing({v.x, base, v.y}, {u.x, base, u.y}, {u.x, top, u.y}, {v.x, top, v.y}, {mx, 0, (u.y + v.y) * .5f - zc});
        }
        m.st = k == 0 && r.chance(.8f) ? S(0x687a40, M_GRASS, .95f) : S(c * 1.12f, M_ROCK, .95f);
        uint32_t i0 = 0;
        for (int i = 0; i < N; i++) {
          vec2 u = p[N - 1 - i];
          uint32_t v = m.vert({u.x, top, u.y}, {0, 1, 0}, {u.x, u.y});
          if (!i) i0 = v;
        }
        for (int i = 1; i + 1 < N; i++) m.tri(i0, i0 + i, i0 + i + 1);
        if (fine) solidPoly(p, base, top, SF_CONCRETE);
      }
    }
  }
  static float cliffFace(float z) { return fabsf(terrainY(brink(z) + 4.2f, z) - NJ_Y); }  // how far the land has fallen just east of the brink
  static bool hitsRoad(float x, float z, float r) {
    if (z >= -1920 && z <= -1300) {
      static const Way climb(casinoClimb());
      return climb.dist({x, 0, z}) < NJ_HW + r;
    }
    if (z >= -90 && z <= 240) {
      static const Way w(cliffRoad());
      if (w.dist({x, 0, z}) < NJ_HW + r) return true;
    }
    if (z >= 790 && z <= 1060) {
      static const Way ws(cliffRoadSouth());
      if (ws.dist({x, 0, z}) < NJ_HW + r) return true;
    }
    return false;
  }
  void bank(const Rect &t, bool fine) {
    if (t.x1 < NjLand::CX0 || t.x0 > NJ_SHORE) return;
    const float xa = NjLand::CX0, xb = -1308, z0 = t.z0, z1 = t.z1;
    auto H = [](float x, float z) {
      float y = terrainY(std::min(x, -1306.1f), z);
      return hitsRoad(x, z, .6f) ? y - .14f : y;
    };
    const float g0 = NjLand::CZ0 + 2 * floorf((z0 - NjLand::CZ0) * .5f), g1 = NjLand::CZ0 + 2 * ceilf((z1 - NjLand::CZ0) * .5f);
    // Keep the shelf under the highway even on distant tiles. A 9 m
    // triangle can bridge the inside edge of a bend and cover the asphalt.
    const bool ascentTile = z0 < -1330 && z1 > -1920;
    const bool detailed = fine || ascentTile;
    ground_mesh(
        xa, xb, detailed ? g0 : z0, detailed ? g1 : z1, detailed ? 39 : 13, detailed ? (int)roundf((g1 - g0) * .5f) : 15,
        [&](float x, float z) {
          if (x < NJ_TOP + 1 && fabsf(z - BR_Z) < BR_OUT + .3f) return std::min(H(x, z), NJ_Y - .08f);
          return x < NjLand::CX0 + .5f ? NJ_Y : H(x, z);
        },
        earth);
    columns(t, fine);  // under the end of the bridge road
    {
      MB m = mb();
      const float st = fine ? 2.f : 9.f;
      for (vec2 band : {vec2{-90.f, 240.f}, vec2{790.f, 1060.f}}) {
        for (float z = std::max(fine ? g0 : z0, band.x); z < std::min(z1, band.y) - .01f; z += st) {
          float a = terrainY(-1308.02f, z), b = terrainY(-1308.02f, z + st);
          if (std::max(a, b) < NJ_LOW + .15f) continue;
          m.st = S(0x8a7e70, M_STONE, .95f, 0, .7f);
          m.quad({-1308, NJ_LOW - .2f, z + st}, {-1308, NJ_LOW - .2f, z}, {-1308, a + .05f, z}, {-1308, b + .05f, z + st});
          if (fine) solidBox({-1308.5f, NJ_LOW - 1, z}, {-1308, std::max(a, b) + .05f, z + st}, SF_CONCRETE);
        }
      }
    }  // retaining wall behind River Road
    // Cliff roads and their retaining walls. The waterfront continuation
    // joins River Road end-on, unlike the two older T-junctions.
    auto buildCliffRoad = [&](const std::vector<vec3> &pts, float joinZ, const char *railName, bool ascent = false) {
      Way w(pts);
      size_t n = w.p.size() - 1;
      const Finish st = S(0x8a7e70, M_STONE, .95f, 0, .7f), cp = S(0xa89c8a, M_STONE, .85f, 0, 1);
      std::vector<vec3> rl[2];
      auto flush = [&](int e) {
        if (rl[e].size() > 1) rail(rl[e], SF_CONCRETE, railName);
        rl[e].clear();
      };
      for (size_t i = 0; i < n; i++) {
        vec3 a = w.p[i], b = w.p[i + 1], c = (a + b) * .5f;
        if (!t.has(c.x, c.z) || c.x < NJ_AV[0] + NJ_HW || (!ascent && c.x > RIVER_RD - NJ_HW + .5f)) {
          flush(0);
          flush(1);
          continue;
        }
        // Run the asphalt under the inside lip of each guard wall.
        const float edge = NJ_HW + (ascent && c.x >= NjLand::CX0 ? .4f : 0.f);
        ribbon(w, i, i + 1, -edge, edge, .006f, S(0x434345, M_ASPHALT, .9f));
        if (ascent && fine) {
          // Overlap wedge ends across the outer edge of the curves.
          const float grow = i == 0 || i + 2 == n ? 0.f : .24f;
          slope(a, b, NJ_HW, .24f, .006f, SF_ASPHALT, false, grow);
        }
        if (c.x < NjLand::CX0) continue;
        for (int e = 0; e < 2; e++) {
          float s = e ? 1 : -1;
          vec3 q0 = w.off(i, s * (NJ_HW + .55f)), q1 = w.off(i + 1, s * (NJ_HW + .55f)), out = c + (w.s[i] + w.s[i + 1]) * (.5f * s * (NJ_HW + 4.5f));
          float y = terrainY(out.x, out.z);
          if (c.x > -1312 && fabsf(c.z - joinZ) < (ascent ? 28 : 14)) {
            if (fine) flush(e);
            continue;
          }
          bool up = y > c.y + 1.2f, dn = y < c.y - .5f;
          float h = ascent ? .92f : up ? std::min(y - c.y + .4f, 3.2f) : dn || w.s[i].y != 0 ? .85f : .3f;
          Way g({q0, q1});
          wall(g, 0, 1, 0, .5f, -1.2f, h, st, cp);
          if (!fine) continue;
          slope(q0, q1, .25f, 1.2f, h, SF_CONCRETE, h < 1, .05f);
          if (h < 1) {
            if (rl[e].empty()) rl[e].push_back(q0 + vec3{0, h + .01f, 0});
            rl[e].push_back(q1 + vec3{0, h + .01f, 0});
          } else
            flush(e);
        }
      }
      flush(0);
      flush(1);
      if (fine) {
        auto in = [&](float s) {
          vec3 c = w.at(s);
          return t.has(c.x, c.z) && c.x > NJ_AV[0] + 12 && (ascent || c.x < RIVER_RD - 12);
        };
        for (float s = 10; s < w.len_ - 12; s += 6)
          if (ascent ? in(s + 3) : in(s) && in(s + 6)) {
            for (float o : {-.14f, .14f}) stripe(w, s, s + 6, o, .1f, 0xd8a81c);
            for (float o : {-6.1f, 6.1f}) stripe(w, s, s + 6, o, .09f, 0xe0dccf);
          }
        for (float s = 46; s < w.len_ - 30; s += 34)
          if (in(s)) {
            vec3 d, c = w.at(s, &d);
            vec3 r = norm(vec3{-d.z, 0, d.x});
            vec3 q = c + r * (NJ_HW + .55f);
            prop(PR_LAMP, {q.x, c.y + (ascent ? .92f : -.1f), q.z}, atan2f(-r.z, -r.x));
          }
        if (ascent) {
          for (int i = 0; i < 2; ++i) {
            const float s = i ? w.len_ - 136.f : 71.f;
            if (!in(s)) continue;
            vec3 d, c = w.at(s, &d);
            vec3 f = norm(flat(d)) * (i ? -1.f : 1.f), r{-f.z, 0, f.x};
            vec3 q = c + r * (NJ_HW + .55f);
            MB m = mb();
            m.st = S(0x98a0a4, M_METAL, .48f);
            m.cyl(q, q + vec3{0, 3.75f, 0}, .085f, .085f, 8);
            roadSignBoard(q - f * .2f - r * .55f + vec3{0, 2.4f, 0}, r * 4.2f, 1.4f, tRoad[5 + i]);
          }
          return;
        }
        for (float s : {w.len_ * .30f, w.len_ * .55f})
          if (in(s)) {
            vec3 d, c = w.at(s, &d), r = norm(vec3{-d.z, 0, d.x}), q = c + r * (NJ_HW + .2f);
            MB m = mb();
            m.st = S(0x9aa0a2, M_METAL, .5f);
            m.cyl(q, q + vec3{0, 2.2f, 0}, .035f, .035f, 6);
            vec3 f = norm(flat(d));
            decal(m, q + vec3{0, 2.0f, 0} - f * .06f - r * .55f, r * 1.1f, {0, 1.1f, 0}, tRoad[0]);
          }
      }
    };
    if (t.meets(-1430, -1290, -60, 230)) buildCliffRoad(cliffRoad(), -40.f, "Cliff Road Wall");
    if (t.meets(-1430, -1290, 795, 1045)) buildCliffRoad(cliffRoadSouth(), 1018.f, "South Cliff Wall");
    if (ascentTile) buildCliffRoad(casinoClimb(), -1330.f, "Casino City Drive", true);
    // low bank: river road, its verges and the bulkhead
    float sz0 = z0, sz1 = z1;
    const float R = RIVER_RD;
    MB m = mb();
    auto strip_ = [&](float x0, float x1, float a, float b, Finish f, float y) {
      a = std::max(a, sz0);
      b = std::min(b, sz1);
      if (b - a < .01f) return;
      m.st = f;
      m.quad({x0, y, b}, {x1, y, b}, {x1, y, a}, {x0, y, a});
    };
    const float ZN = -1330, ZS = 1026;
    const Finish gr = S(0x687a40, M_GRASS, .95f), pv = S(0xaca496, M_SIDEWALK, .9f);
    street_(t, {R, NJ_LOW, ZN}, {R, NJ_LOW, ZS + 7}, NJ_HW, {-40, 560, 860, 1018}, fine);
    strip_(-1308, NJ_SHORE, -3000, -1450, gr, NJ_LOW);
    strip_(-1308, NJ_SHORE, -1450, ZN, gr, NJ_LOW - .04f);
    strip_(-1308, NJ_SHORE, ZS + 7, 3000, gr, NJ_LOW);
    strip_(-1308, R - NJ_HW, ZN, ZS + 7, gr, NJ_LOW);
    strip_(R + NJ_HW, NJ_SHORE, ZN, YARD_Z0, gr, NJ_LOW - .01f);
    // Leave open-cut gap (z = 1007..1030) for Palisade Tunnel NJ portal approach ramp.
    strip_(R + NJ_HW, NJ_SHORE, YARD_Z0, 1007.f, S(0x4c4c4e, M_ASPHALT, .95f), NJ_LOW);
    strip_(R + NJ_HW, NJ_SHORE, 1030.f, ZS + 7, S(0x4c4c4e, M_ASPHALT, .95f), NJ_LOW);
    slabIn(t, R + NJ_HW, R + NJ_HW + 2.6f, ZN + 8, 1005.f, NJ_LOW, pv, fine);
    // Curved NJ shoreline: natural basalt riprap coves & headlands outside fixed dock/fill zones
    const float shStep = fine ? 9.f : 15.f;
    for (float z = z0; z < z1 - .01f; z += shStep) {
      float zn = std::min(z1, z + shStep);
      float zm = (z + zn) * .5f;
      if (onFill(NJ_SHORE + 1, zm)) continue;
      float xa = njShoreX(z), xb = njShoreX(zn);
      bool natural = std::max(xa, xb) > NJ_SHORE + 4.f;
      if (natural) {
        float ia = std::max(NJ_SHORE, xa - 7.f), ib = std::max(NJ_SHORE, xb - 7.f);
        m.st = gr;
        if (ia > NJ_SHORE + .05f || ib > NJ_SHORE + .05f)
          m.quad({NJ_SHORE, NJ_LOW - .01f, zn}, {ib, NJ_LOW - .01f, zn}, {ia, NJ_LOW - .01f, z}, {NJ_SHORE, NJ_LOW - .01f, z});
        m.st = S(0x746b60, M_ROCK, .95f);
        m.quad({ib, NJ_LOW - .01f, zn}, {xb, WATER_Y + .25f, zn}, {xa, WATER_Y + .25f, z}, {ia, NJ_LOW - .01f, z});
        m.quad({xb, RIVERBED, zn}, {xa, RIVERBED, z}, {xa, WATER_Y + .25f, z}, {xb, WATER_Y + .25f, zn});
        if (fine) {
          solidPoly({{NJ_SHORE - .5f, z}, {ia, z}, {ib, zn}, {NJ_SHORE - .5f, zn}}, RIVERBED, NJ_LOW, SF_DIRT);
          solidPoly({{ia, z}, {xa, z}, {xb, zn}, {ib, zn}}, RIVERBED, WATER_Y + .35f, SF_DIRT);
        }
      } else {
        m.st = S(0x6b6154, M_STONE, .95f, 0, .6f);
        m.quad({xb, RIVERBED, zn}, {xa, RIVERBED, z}, {xa, NJ_LOW, z}, {xb, NJ_LOW, zn});
        if (fine) solidBox({std::min(xa, xb) - 1.2f, RIVERBED, z}, {std::max(xa, xb), NJ_LOW, zn}, SF_CONCRETE);
      }
    }
    // Northern NJ Hudson Cove Boat Launch & Picnic Grove (z = -1330..-1295)
    const vec3 rd{R + 6.5f, NJ_LOW, ZN - 6};
    if (t.has(rd.x, rd.z)) {
      m.st = S(0x434345, M_ASPHALT, .9f);
      int n = fine ? 32 : 12;
      vec3 c0 = rd + vec3{0, .022f, 0};
      uint32_t ci = m.vert(c0, {0, 1, 0}, {c0.x, -c0.z});
      uint32_t base = (uint32_t)m.out->v.size();
      // Retain a half-circle pullout on the water side, clear of through lanes.
      for (int i = 0; i <= n / 2; i++) {
        vec3 p = c0 + yawDir(2 * PI * i / n - PI * .5f) * 13;
        m.vert(p, {0, 1, 0}, {p.x, -p.z});
      }
      for (int i = 0; i < n / 2; i++) m.tri(base + i, ci, base + i + 1);
      // Sloped concrete boat launch ramp descending into the northern Hudson cove
      vec3 ra{-1282.f, NJ_LOW + .02f, -1312.f}, rb{-1258.f, WATER_Y - .35f, -1312.f};
      Way lw({ra, rb});
      ribbon(lw, 0, 1, -5.5f, 5.5f, .02f, S(0x88847c, M_STONE, .92f, 0, .7f));
      if (fine) {
        slope(ra, rb, 5.5f, 1.5f, .02f, SF_CONCRETE);
        // Floating timber boat dock beside the launch ramp
        const float dockY = -1.25f;
        m.st = S(0x7a6a56, M_WOOD, .9f, 0, .5f);
        m.quad({-1270.f, dockY, -1320.f}, {-1236.f, dockY, -1320.f}, {-1236.f, dockY, -1325.f}, {-1270.f, dockY, -1325.f});
        solidBox({-1270.f, RIVERBED, -1325.f}, {-1236.f, dockY, -1320.f}, SF_WOOD);
        slope({-1277.f, NJ_LOW, -1322.5f}, {-1269.f, dockY, -1322.5f}, 2.2f, .4f, .02f, SF_WOOD);
        std::vector<vec3> g;
        for (int i = 0; i <= 7; i++) g.push_back(rd + yawDir(-PI * .425f + PI * .425f * i / 7) * 13.3f);
        for (size_t i = 0; i + 1 < g.size(); i++)
          prop(PR_TIMBER_RAIL, (g[i] + g[i + 1]) * .5f, atan2f(g[i + 1].z - g[i].z, g[i + 1].x - g[i].x));
        prop(PR_PICNIC, {-1284.f, NJ_LOW, -1344.f}, 0);
        prop(PR_PICNIC, {-1284.f, NJ_LOW, -1352.f}, 0);
        prop(PR_BENCH, rd + vec3{8, 0, -15.5f}, -PI / 2);
        prop(PR_LAMP, rd + vec3{2, 0, -14.4f}, PI / 2);
        prop(PR_TRASH, rd + vec3{11, 0, -13.5f}, 0);
      }
    }
    // Northern Hudson Basalt Shoal Islet & Navigation Beacon (offshore at SHOAL_X, SHOAL_Z)
    if (SHOAL_Z >= t.z0 && SHOAL_Z < t.z1 && t.x1 >= NJ_SHORE - 20.f) {
      const int nr_ = fine ? 20 : 10, nt = fine ? 18 : 10;
      uint32_t v0 = (uint32_t)m.out->v.size();
      for (int j = 0; j <= 4; j++) {
        float frac = (float)j / 4.f;
        for (int i = 0; i <= nt; i++) {
          float ang = TAU * i / nt;
          float wobble = 1.f + .16f * sinf(ang * 3.f + .7f) + .09f * cosf(ang * 5.f - 1.1f);
          float x = SHOAL_X + cosf(ang) * SHOAL_RX * wobble * frac;
          float z = SHOAL_Z + sinf(ang) * SHOAL_RZ * wobble * frac;
          float y = lerp(1.55f, WATER_Y - .8f, frac * frac);
          m.st = S(j < 2 ? 0x626b40 : 0x6e665c, j < 2 ? M_GRASS : M_ROCK, .94f);
          m.vert({x, y, z}, norm(vec3{cosf(ang) * .35f * frac, 1.f, sinf(ang) * .35f * frac}), {x, z});
        }
      }
      for (int j = 0; j < 4; j++)
        for (int i = 0; i < nt; i++) {
          uint32_t a = v0 + j * (nt + 1) + i, b = a + nt + 1;
          m.tri(a, b, b + 1);
          m.tri(a, b + 1, a + 1);
        }
      // Red/white steel channel beacon tower on the shoal crest
      m.st = S(0xb82824, M_METAL, .55f);
      m.cyl({SHOAL_X, 1.3f, SHOAL_Z}, {SHOAL_X, 6.2f, SHOAL_Z}, .55f, .28f, 8);
      m.st = S(0xf0ece2, M_PLAIN, .6f);
      m.cyl({SHOAL_X, 3.2f, SHOAL_Z}, {SHOAL_X, 4.6f, SHOAL_Z}, .44f, .38f, 8);
      m.st = S(0xff4a3a, M_GLOW, .4f, .9f);
      m.ball({SHOAL_X, 6.5f, SHOAL_Z}, {.36f, .36f, .36f}, 8, 6);
      if (fine) {
        solid(SOL_CYL, {SHOAL_X, 0, SHOAL_Z}, {SHOAL_RX * .88f, 0, SHOAL_RZ * .88f}, 0, RIVERBED, 1.4f, 1.4f, SF_DIRT);
        solid(SOL_CYL, {SHOAL_X, 0, SHOAL_Z}, {.6f, 0, .6f}, 0, 1.2f, 6.5f, 6.5f, SF_METAL, true);
        (void)nr_;
      }
    }
    for (int i = 0; i < 46; i += fine ? 1 : 3) {
      Rng q(i * 977 + (int)z0 * 5 + 7);
      float x = q.r(-1368, -1313), z = q.r(z0, z1), y = terrainY(x, z);
      if (hitsRoad(x, z, 3.2f) || (y > 12 && terrainN(x, z).y < .5f) || fabsf(z - BR_Z) < 18) continue;
      if (q.chance(.6f))
        grove(x, y - .3f, z, q.r(5, 9), fall(q), i + (int)z, fine);
      else if (fine)
        foliage(m, {x, y + .4f, z}, {1.1f, .6f, 1.1f}, 26, q, .26f);
    }
    if (!fine) {
      for (float z = z0 + 20; z < z1; z += 32)
        if (z > ZN + 24 && z < ZS - 14 && fabsf(z + 26) > 12) {
          Rng q((int)z);
          grove(R - NJ_HW - 2.2f, NJ_LOW, z, 7.5f, fall(q), (int)z & 1023, false);
        }
      return;
    }
    Rng r((int)z0 * 3 + 11);
    for (float z = z0; z < z1; z += 1.8f) {
      if (onFill(NJ_SHORE + 1, z)) continue;
      float s = r.r(.55f, 1.35f);
      float sx = njShoreX(z);
      m.st = S(rgb(0x7a7268) * r.r(.7f, 1.15f), M_ROCK, .95f);
      m.ball({sx + r.r(-.8f, 1.6f), WATER_Y + r.r(-.4f, .9f), z}, {s, s * .7f, s}, 6, 4);
    }  // riprap
    for (float z = ceilf(z0 / 60) * 60; z < z1; z += 60)
      if (!onFill(NJ_SHORE + 1, z + 13)) ladder({NJ_SHORE + 1.6f, WATER_Y, z + 13}, 0, NJ_LOW - WATER_Y);
    for (float z = z0 + 6; z < z1; z += 32)
      if (z > ZN + 10 && z < ZS - 14 && fabsf(z + 40) > 12 && fabsf(z - 560) > 14 && fabsf(z - 860) > 14 && fabsf(z - 1018) > 14) {
        prop(PR_LAMP, {R + NJ_HW + .5f, NJ_LOW, z}, PI);
        if (z > ZN + 24 && z < YARD_Z0) grove(R - NJ_HW - 2.2f, NJ_LOW, z + 14, r.r(6, 9), fall(r), (int)(z * 7) & 1023, true);
      }
  }
  // Woods on level ground, with clearings full of brambles.
  void woods(const Rect &t, float x0, float x1, float z0, float z1, float y, float gap, bool fine) {
    if (!t.meets(x0, x1, z0, z1)) return;
    float k = fine ? gap : gap * 1.35f;
    for (float x = x0; x < x1; x += k)
      for (float z = z0; z < z1; z += k) {
        Rng r((int)(x * 31) * 1009 + (int)(z * 17));
        float a = x + r.r(0, k), b = z + r.r(0, k);
        const float wild = landNoise(a * .035f + 7, b * .035f);
        if (!t.has(a, b) || a >= x1 || b >= z1 || inPit(a, b)) continue;
        if (wild < .36f) {
          if (fine) {
            MB m = mb();
            foliage(m, {a, y + .5f, b}, {1.5f, .7f, 1.5f}, 30, r, .24f, .1f);
          }
          continue;
        }
        grove(a, y, b, r.r(5.5f, 9) + wild * 6, fall(r), (int)(a * 3 + b * 5) & 4095, fine);
      }
  }
  // ---- the quarry with its dirt track ----
  void quarry(const Rect &t, bool fine) {
    float a = std::max(t.x0, PIT_X0), b = std::min(t.x1, PIT_X1), c = std::max(t.z0, PIT_Z0), d = std::min(t.z1, PIT_Z1);
    if (b - a < .5f || d - c < .5f) return;
    float g = fine ? 1.f : 6.f;
    ground_mesh(
        a, b, c, d, std::max(1, (int)roundf((b - a) / g)), std::max(1, (int)roundf((d - c) / g)),
        [](float x, float z) { return njLand().pitY(std::min(x, PIT_X1 - .01f), std::min(z, PIT_Z1 - .01f)); }, dirt);
    if (!fine) return;
    Rng r((int)(a + c * 7));
    MB m = mb();
    const auto &C = njCourse();
    auto nearTrack = [&](float x, float z) {
      float q = 1e9f;
      for (size_t i = 0; i < C.p.size(); i += 4) q = std::min(q, (C.p[i].x - x) * (C.p[i].x - x) + (C.p[i].z - z) * (C.p[i].z - z));
      return sqrtf(q);
    };
    auto Y = [](float x, float z) { return terrainY(x, z); };
    for (size_t i = 0; i < C.gate.size(); i++) {
      vec2 q = C.gate[i];
      if (!t.has(q.x, q.y)) continue;
      size_t k = 0;
      float bd = 1e9f;
      for (size_t j = 0; j < C.p.size(); j++) {
        float e = len(vec2{C.p[j].x, C.p[j].z} - q);
        if (e < bd) {
          bd = e;
          k = j;
        }
      }
      vec3 f = norm(flat(C.p[(k + 2) % C.p.size()] - C.p[k])), s{-f.z, 0, f.x};
      for (float o : {-5.2f, 5.2f}) {
        vec3 p = C.p[k] + s * o;
        p.y = Y(p.x, p.z);
        m.st = S(i ? 0xe8b01a : 0xd8301f, M_PLAIN, .5f);
        m.cyl(p, p + vec3{0, i ? 1.6f : 5.f, 0}, i ? .16f : .1f, i ? .10f : .1f, 10);
        if (!i) solid(SOL_CYL, p, {.1f, 0, .1f}, 0, p.y, p.y + 5, p.y + 5, SF_METAL, true);
      }
      if (!i) {
        vec3 A = C.p[k] - s * 5.2f, B = C.p[k] + s * 5.2f;
        A.y = B.y = PIT_Y + 4.0f;
        roadSignBoard(A, B - A, 1.3f, tRoad[1], .08f);
        roadSignBoard(B + f * .1f, A - B, 1.3f, tRoad[1], .08f);
        m.st = S(0xf0ece2, M_PAINT, .8f);
        for (int u = 0; u < 8; u++)
          for (int v = 0; v < 2; v++)
            if ((u + v) & 1) {
              vec3 o = C.p[k] - s * 4 + s * (float)u + f * (float)v;
              o.y = PIT_Y + .13f;
              m.quad(o, o + s, o + s + f, o + f);
            }
      }
    }
    // tyre walls on the outside of the bends, hay bales, spectators' bank, a start hut and machines
    for (size_t i = 0; i + 40 < C.p.size(); i += 30) {
      vec3 u = norm(flat(C.p[i + 6] - C.p[i])), v = norm(flat(C.p[i + 30] - C.p[i + 24]));
      float tn = cross(u, v).y;
      if (fabsf(tn) < .35f) continue;
      vec3 q = C.p[i + 15], o = norm(vec3{-u.z, 0, u.x} + vec3{-v.z, 0, v.x}) * (tn > 0 ? 9.4f : -9.4f) + q;
      if (!t.has(o.x, o.z) || nearTrack(o.x, o.z) < 7) continue;
      o.y = Y(o.x, o.z);
      float yaw = r.r(0, 3);
      prop(PR_TIREWALL, o, yaw);
    }
    for (int i = 0; i < 90; i++) {
      float x = r.r(a, b), z = r.r(c, d), y = Y(x, z);
      vec3 n = terrainN(x, z);
      if (nearTrack(x, z) < 6.5f || fabsf(x - (PIT_X0 + 12)) < 8) continue;
      float s = r.r(.3f, 1.3f);
      if (n.y > .8f && r.chance(.3f)) {
        foliage(m, {x, y + .3f, z}, {.8f, .5f, .8f}, 20, r, .22f);
        continue;
      }
      m.st = S(rgb(0x8a7462) * r.r(.7f, 1.1f), M_ROCK, .95f);
      m.ball({x, y + s * .2f, z}, {s, s * .7f, s * r.r(.7f, 1.2f)}, 7, 5);
      if (s > .7f) solid(SOL_CYL, {x, 0, z}, {s * .75f, 0, s * .75f}, 0, y - 1, y + s * .7f, y + s * .7f, SF_CONCRETE, true);
    }
    if (t.has(-1700, 556)) digger({-1700, Y(-1700, 556), 556}, .7f);
    if (t.has(-1660, 740)) digger({-1628, Y(-1628, 742), 742}, 3.6f);
  }
  void digger(vec3 p, float yaw) {
    MB m = mb();
    m.X = mAt(p, yaw);
    m.st = S(0x24262a, M_RUBBER, .9f);
    for (float z : {-1.25f, 1.25f}) m.roundBox({0, .5f, z}, {2.1f, .5f, .38f}, .3f);
    m.st = S(0xe0a21c, M_CARPAINT, .5f);
    m.box({-.5f, 1.7f, 0}, {1.9f, .7f, 1.3f});
    m.box({.8f, 2.5f, -.75f}, {.75f, .85f, .55f});
    m.st = S(0x24343a, M_METAL, .15f, 0, .8f);
    m.box({.82f, 2.7f, -.75f}, {.77f, .5f, .57f});
    m.st = S(0xe0a21c, M_CARPAINT, .5f);
    strut(m, {1.2f, 1.9f, .4f}, {4.4f, 5.0f, .4f}, .4f, .6f, true);
    strut(m, {4.4f, 5.0f, .4f}, {6.4f, 2.2f, .4f}, .32f, .42f, true);
    m.st = S(0x55585a, M_METAL, .6f);
    plate(m, {6.0f, 1.2f, 1.1f}, {7.2f, 1.6f, 1.1f}, {7.2f, 1.6f, -.3f}, {6.0f, 1.2f, -.3f}, .7f);
    solid(SOL_BOX, p, {2.4f, 0, 1.6f}, yaw, p.y, p.y + 2.4f, p.y + 2.4f, SF_METAL);
  }
  // ---- Palisade Heights ----  the town on the plateau
  void blk(vec3 lo, vec3 hi, Finish f, bool fine, int surf = SF_CONCRETE, int skip = 4) {
    MB m = mb();
    m.st = f;
    m.bbox(lo, hi, skip);
    if (fine) solidBox(lo, hi, surf);
  }
  // Clapboard: overlapping strips, each a little proud at its lower edge. width(y) narrows the wall under a gable. Far away it is one face.
  void clap(vec3 o, vec3 r, vec3 n, float w, float y0, float y1, unsigned c, bool fine, float gable = 0) {
    MB m = facade(o, r, n);
    m.st = S(c, M_PLAIN, .75f);
    if (!fine) {
      m.quad({0, y0, 0}, {w, y0, 0}, {w, y1, 0}, {0, y1, 0});
      if (gable > 0) m.quad({0, y1, 0}, {w, y1, 0}, {w * .5f, y1 + gable, 0}, {w * .5f, y1 + gable, 0});
      return;
    }
    float h = .22f;
    for (float y = y0; y < y1 + gable - .02f; y += h) {
      float t = std::min(y + h, y1 + gable), a = y > y1 ? w * .5f * (y - y1) / gable : 0, b = t > y1 ? w * .5f * (t - y1) / gable : 0;
      m.quad({a, y, .028f}, {w - a, y, .028f}, {w - b, t, 0}, {b, t, 0});
      m.quad({a, y, 0}, {w - a, y, 0}, {w - a, y, .028f}, {a, y, .028f});
    }
  }
  // Pitched roof over a w (z) x d (x) box in the current frame, ridge along x or z.
  static void roof2(MB &m, float x0, float x1, float z0, float z1, float y, float h, bool ridgeX, float ov, Finish f) {
    m.st = f;
    if (ridgeX) {
      float zc = (z0 + z1) * .5f, k = h / (zc - z0) * ov;
      plate(m, {x0 - ov, y - k, z1 + ov}, {x1 + ov, y - k, z1 + ov}, {x1 + ov, y + h, zc}, {x0 - ov, y + h, zc}, .14f);
      plate(m, {x1 + ov, y - k, z0 - ov}, {x0 - ov, y - k, z0 - ov}, {x0 - ov, y + h, zc}, {x1 + ov, y + h, zc}, .14f);
    } else {
      float xc = (x0 + x1) * .5f, k = h / (xc - x0) * ov;
      plate(m, {x1 + ov, y - k, z1 + ov}, {x1 + ov, y - k, z0 - ov}, {xc, y + h, z0 - ov}, {xc, y + h, z1 + ov}, .14f);
      plate(m, {x0 - ov, y - k, z0 - ov}, {x0 - ov, y - k, z1 + ov}, {xc, y + h, z1 + ov}, {xc, y + h, z0 - ov}, .14f);
    }
  }
  // A dwelling. p: middle of the front wall on the ground, yaw: the way it faces.
  void house(vec3 p, float yaw, int seed, bool fine) {
    Rng r(seed * 7919 + 13);
    static const unsigned side[] = {0xe8e2d0, 0xc8d2d4, 0xd8cda8, 0xb8c4b0, 0xe0c8b0, 0x9aa8b0, 0xd0d0cc, 0xb09a88, 0x8fa08a, 0xe4dcc4},
                          tr[] = {0xf4f2ea, 0xf4f2ea, 0x3a4a3a, 0x6a2a24, 0x2a3a52}, rf[] = {0x4a4644, 0x5a4a40, 0x3c4246, 0x6a4a3c, 0x54504a};
    const int type = r.i(8);
    const bool brick = type == 1 || type == 5;
    const float w = type == 3 ? 8 : type == 4 ? 11 : r.r(7.4f, 9.2f), d = type == 4 ? 9 : r.r(10, 12.5f), F = 2.9f, b0 = brick ? .5f : r.r(.45f, .9f);
    const int fl = type == 3 ? 3 : type == 4 ? 1 : 2;
    const float h = b0 + fl * F, x0 = -d, z0 = -w * .5f, z1 = w * .5f;
    unsigned wall = brick ? (r.chance(.5f) ? 0x8a4a38 : 0xa06a4c) : side[r.i(10)], trim = tr[r.i(5)], rc = rf[r.i(5)];
    const bool flat_ = brick || type == 3;
    mat4 X = mAt(p, yaw);
    auto Wd = [&](vec3 q) { return xform(X, q); };
    auto Dr = [&](vec3 q) { return xdir(X, q); };
    MB m = mb();
    m.X = X;
    vec3 o[4] = {{0, 0, z1}, {x0, 0, z1}, {x0, 0, z0}, {0, 0, z0}}, rr[4] = {{0, 0, -1}, {1, 0, 0}, {0, 0, 1}, {-1, 0, 0}},
         nn[4] = {{1, 0, 0}, {0, 0, 1}, {-1, 0, 0}, {0, 0, -1}};
    const float wl[4] = {w, d, w, d};
    const float gh = flat_ ? 0 : w * r.r(.34f, .5f);
    const bool ridgeX = type != 2 && type != 4;
    m.st = S(0x9a9488, M_STONE, .9f, 0, .5f);
    m.bbox({x0 + .05f, 0, z0 + .05f}, {-.05f, b0, z1 - .05f}, fine ? 12 : 13);
    const float gz = type == 2 || type == 4 ? d * .32f : gh;
    for (int s = 0; s < 4; s++) {
      bool front = s == 0, gab = !flat_ && (ridgeX ? s % 2 == 0 : s % 2 == 1);
      if (brick) {
        MB q = facade(Wd(o[s]), Dr(rr[s]), Dr(nn[s]));
        q.st = S(wall, M_BRICK, .9f, 0, .6f);
        q.quad({0, b0, 0}, {wl[s], b0, 0}, {wl[s], h, 0}, {0, h, 0});
      } else
        clap(Wd(o[s]), Dr(rr[s]), Dr(nn[s]), wl[s], b0, h, wall, fine, gab ? gz : 0);
      int nx = s % 2 ? (fine ? 3 : 1) : !fine && s == 2 ? 2 : type == 4 ? 4 : 3;
      panes(Wd(o[s] + vec3{0, b0, 0}), Dr(rr[s]), Dr(nn[s]), wl[s], nx, fl, front ? 1.15f : .95f, 1.45f, .85f, F, seed * 3 + s,
            fine ? (brick ? 0xd8d0c0 : trim) : 0);
    }
    if (!brick && fine) {
      m.st = S(0xf4f2ea, M_PLAIN, .6f);
      for (float x : {x0, 0.f})
        for (float z : {z0, z1}) m.box({x, (b0 + h) * .5f, z}, {.09f, (h - b0) * .5f, .09f}, 12);
    }
    if (flat_) {
      m.st = S(0x55504a, M_ROOF, .95f);
      m.quad({x0, h, z1}, {0, h, z1}, {0, h, z0}, {x0, h, z0});
      m.st = S(brick ? 0xc8bfa8 : trim, M_STONE, .8f, 0, 1);
      m.bbox({-.05f, h - .35f, z0 - .1f}, {.32f, h + .45f, z1 + .1f}, fine ? 0 : 4);
      if (fine) {
        m.st = S(brick ? wall : 0x8a8478, brick ? M_BRICK : M_PLAIN, .9f, 0, .6f);
        for (float z : {z0, z1 - .2f}) m.bbox({x0, h, z}, {0, h + .35f, z + .2f}, 4);
      }
    } else {
      if (fine)
        roof2(m, x0, 0, z0, z1, h, gz, ridgeX, .45f, S(rc, M_ROOF, .95f));
      else {
        m.st = S(rc, M_ROOF, .95f);
        const float e = .45f;
        if (ridgeX)
          for (float s : {-1.f, 1.f}) m.quad({x0 - e, h - .2f, s * (z1 + e)}, {e, h - .2f, s * (z1 + e)}, {e, h + gz, 0}, {x0 - e, h + gz, 0});
        else
          for (float s : {-1.f, 1.f})
            m.quad({x0 * .5f + s * (d * .5f + e), h - .2f, z0 - e}, {x0 * .5f + s * (d * .5f + e), h - .2f, z1 + e}, {x0 * .5f, h + gz, z1 + e},
                   {x0 * .5f, h + gz, z0 - e});
      }
      if (fine && type != 4) {
        m.st = S(0x8a4a38, M_BRICK, .9f, 0, .6f);
        m.box({x0 * .62f, h + gz * .7f + .6f, z0 + w * .3f}, {.38f, gz * .3f + .8f, .32f});
      }
    }
    // the entrance: porch, stoop or stacked porches
    const float dz = type == 4 ? 1.2f : (r.chance(.5f) ? z0 + w * .5f / 3 : z1 - w * .5f / 3), pd = brick ? 0 : 2.1f;
    if (type == 0 || type == 6 || type == 7 || type == 3) {
      for (int f = 0; f < (type == 3 ? 3 : 1); f++) {
        float y = b0 + f * F;
        m.st = S(0x8a8478, M_WOOD, .8f, 0, .3f);
        m.bbox({0, y - .18f, z0}, {pd, y, z1}, fine ? 0 : 53);
        m.st = S(trim == 0x3a4a3a ? 0xf4f2ea : trim, M_PLAIN, .6f);
        for (float z : {z0 + .12f, 0.f, z1 - .12f})
          if (fine || z != 0) m.bbox({pd - .22f, y, z - .08f}, {pd - .06f, y + 2.5f, z + .08f}, 12);
        m.st = S(rc, M_ROOF, .95f);
        if (type != 3 || f == 2) m.bbox({-.05f, y + 2.5f, z0 - .15f}, {pd + .2f, y + 2.68f, z1 + .15f}, fine ? 0 : 1);
        if (fine) {
          m.st = S(0xf4f2ea, M_PLAIN, .6f);
          for (float s : {z0, z1}) m.bbox({.05f, y + .82f, s - .03f}, {pd - .1f, y + .9f, s + .03f});
          auto railz = [&](float a, float b) {
            if (b - a < .3f) return;
            m.bbox({pd - .18f, y + .82f, a}, {pd - .1f, y + .9f, b});
            for (float z = a + .1f; z < b; z += .17f) m.bbox({pd - .155f, y + .05f, z}, {pd - .125f, y + .82f, z + .03f}, 12);
            vec3 u = Wd({pd - .14f, y + .91f, a}), v = Wd({pd - .14f, y + .91f, b});
            rail({u, v}, SF_WOOD, "Porch Rail");
            solid(SOL_BOX, (u + v) * .5f, {.05f, 0, (b - a) * .5f}, yaw, p.y + y, p.y + y + .9f, p.y + y + .9f, SF_WOOD, true);
          };
          if (f == 0) {
            railz(z0, dz - .8f);
            railz(dz + .8f, z1);
          } else
            railz(z0, z1);
          solid(SOL_BOX, Wd({pd * .5f, 0, 0}), {pd * .5f, 0, w * .5f}, yaw, p.y + y - (f ? .18f : 1), p.y + y, p.y + y, SF_WOOD, f > 0);
          if (f == (type == 3 ? 2 : 0))
            solid(SOL_BOX, Wd({pd * .5f, 0, 0}), {pd * .5f + .1f, 0, w * .5f}, yaw, p.y + y + 2.5f, p.y + y + 2.68f, p.y + y + 2.68f, SF_WOOD, true);
        }
      }
    }
    if (fine) {
      float sx = pd > 0 && (type == 0 || type == 6 || type == 7 || type == 3) ? pd : 0;
      int k = std::max(2, (int)ceilf(b0 / .19f));
      m.st = brick ? S(0xb8ae9c, M_STONE, .85f, 0, .5f) : S(0xa8a296, M_STONE, .85f, 0, .5f);
      for (int i = 0; i < k; i++) m.bbox({sx, 0, dz - .75f}, {sx + .3f * (k - i), b0 * (i + 1) / k, dz + .75f}, 4);
      solid(SOL_WEDGE, Wd({sx + .15f * k, 0, dz}), {.15f * k, 0, .75f}, yaw + PI, p.y, p.y, p.y + b0, SF_CONCRETE, true);
      m.st = S(0x2a2c30, M_METAL, .5f);
      for (float s : {-.72f, .72f}) {
        vec3 a{sx + .3f * k, .85f, dz + s}, b{sx + .05f, b0 + .85f, dz + s};
        m.cyl(a, b, .025f, .025f, 6);
        m.cyl({a.x, 0, a.z}, a, .022f, .022f, 6, false);
        if (s > 0) rail({Wd(a) + vec3{0, .02f, 0}, Wd(b) + vec3{0, .02f, 0}}, SF_METAL, "Stoop Rail");
      }
      MB q = facade(Wd({0, b0, dz + .5f}), Dr({0, 0, -1}), Dr({1, 0, 0}));
      static const unsigned dc[] = {0x6a1f1c, 0x1f3a2c, 0x23324e, 0xf0ece2, 0x4a3422};
      q.st = S(0xf4f2ea, M_PLAIN, .6f);
      q.bbox({-.12f, 0, 0}, {1.12f, 2.35f, .05f}, 16);
      q.st = S(dc[r.i(5)], M_PLAIN, .5f);
      q.bbox({0, 0, .05f}, {1, 2.15f, .08f}, 16);
      q.st = S(0xffffff, M_WINDOW, .1f);
      q.quadUV({.25f, 1.3f, .102f}, {.75f, 1.3f, .102f}, {.75f, 1.95f, .102f}, {.25f, 1.95f, .102f}, {seed * 5.f, 1, seed * 5.f + .5f, 1.6f});
      q.st = S(0xffe0b0, M_GLOW, .5f, .35f);
      q.box({1.3f, 1.95f, .1f}, {.05f, .09f, .05f});
      if (brick) {
        static const unsigned ac[] = {0x2a5a3a, 0x8a2020, 0x2a3a6a};
        m.st = S(ac[seed % 3], M_CLOTH, .8f);
        m.quad({0, b0 + 2.75f, dz + .9f}, {1.4f, b0 + 2.35f, dz + .9f}, {1.4f, b0 + 2.35f, dz - .9f}, {0, b0 + 2.75f, dz - .9f});
        m.quad({1.4f, b0 + 2.35f, dz + .9f}, {1.4f, b0 + 2.15f, dz + .9f}, {1.4f, b0 + 2.15f, dz - .9f}, {1.4f, b0 + 2.35f, dz - .9f});
      }
      if (r.chance(.5f)) dish(m, {-.6f, h + (flat_ ? .1f : gz * .3f), z0 + 1}, .34f, r.r(0, 6));
    }
    // dormer or garage
    if (type == 2 && fine) {
      m.st = S(wall, M_PLAIN, .7f);
      m.bbox({-d * .32f, h, -1.3f}, {-.9f, h + 1.7f, 1.3f}, 4);
      m.st = S(0xffffff, M_WINDOW, .1f);
      m.quadUV({-.88f, h + .5f, .6f}, {-.88f, h + .5f, -.6f}, {-.88f, h + 1.5f, -.6f}, {-.88f, h + 1.5f, .6f}, {seed * 2.f, .9f, seed * 2.f + 1.2f, 1.9f});
      roof2(m, -d * .45f, -.9f, -1.3f, 1.3f, h + 1.7f, .8f, true, .2f, S(rc, M_ROOF, .95f));
    }
    if (type == 4) {
      MB q = facade(Wd({.02f, 0, z0 + 3.6f}), Dr({0, 0, -1}), Dr({1, 0, 0}));
      q.st = S(0xf0ece2, M_CORRUGATE, .7f);
      q.quad({0, .05f, .03f}, {2.9f, .05f, .03f}, {2.9f, 2.4f, .03f}, {0, 2.4f, .03f});
    }
    if (!fine) return;
    solid(SOL_BOX, Wd({x0 * .5f, 0, 0}), {d * .5f, 0, w * .5f}, yaw, p.y - .5f, p.y + h, p.y + h, brick ? SF_BRICK : SF_WOOD);
    if (!flat_) {
      if (ridgeX)
        for (float s : {-1.f, 1.f})
          solid(SOL_WEDGE, Wd({x0 * .5f, 0, s * w * .25f}), {w * .25f, 0, d * .5f}, yaw + (s > 0 ? -PI / 2 : PI / 2), p.y + h, p.y + h, p.y + h + gz, SF_WOOD);
      else
        for (float s : {-1.f, 1.f})
          solid(SOL_WEDGE, Wd({x0 * .5f + s * d * .25f, 0, 0}), {d * .25f, 0, w * .5f}, yaw + (s > 0 ? PI : 0), p.y + h, p.y + h, p.y + h + gz, SF_WOOD);
    }
  }
  // One lot: lawn, path, drive, fence, planting, and the house on it. p: middle of the lot's street edge; w: frontage; D: depth.
  void lot(vec3 p, float yaw, float w, float D, int seed, bool fine) {
    Rng r(seed * 31 + 7);
    mat4 X = mAt(p, yaw);
    auto Wd = [&](vec3 q) { return xform(X, q); };
    MB m = mb();
    m.X = X;
    float set = r.r(4.5f, 6.5f), hz = 1.4f;
    vec3 c = rgb(0x667a40) * r.r(.8f, 1.15f);
    m.st = S(c, M_GRASS, .95f);
    m.quad({-D, .05f, w * .5f}, {0, .05f, w * .5f}, {0, .05f, -w * .5f}, {-D, .05f, -w * .5f});
    house(Wd({-set, 0, hz}), yaw, seed, fine);
    if (!fine) {
      if (seed % 3) {
        vec3 q = Wd({-D + 4, 0, r.r(-w * .3f, w * .3f)});
        grove(q.x, q.y, q.z, r.r(6, 10), fall(r), seed, false);
      }
      return;
    }
    m.st = S(0x8a8680, M_SIDEWALK, .95f);
    m.quad({-set - 11, .075f, -w * .5f + 3.0f}, {0, .075f, -w * .5f + 3.0f}, {0, .075f, -w * .5f + .4f}, {-set - 11, .075f, -w * .5f + .4f});
    m.quad({-set, .075f, hz + .6f}, {0, .075f, hz + .6f}, {0, .075f, hz - .6f}, {-set, .075f, hz - .6f});
    if (r.chance(.3f)) {
      vec3 q = Wd({-.6f, 0, -w * .5f + 4.4f});
      prop(PR_GARBAGE, q, yaw);
    } else {
      vec3 q = Wd({-set - 1.2f, 0, -w * .5f + 3.5f});
      prop(PR_TRASH, q, yaw);
    }
    for (int i = 0; i < 4; i++) {
      float z = r.r(hz - 4, w * .5f - .8f);
      if (fabsf(z - hz) < 1.6f) continue;
      foliage(m, {-set + .9f, .4f, z}, {.6f, .4f, .7f}, 18, r, .2f, .1f);
    }
    float pool = w * .5f - 3.2f;
    if (r.chance(.55f)) {
      const float tz = r.r(-w * .3f, w * .3f);
      if (tz > 0) pool = -pool;
      vec3 q = Wd({-D + r.r(3, 8), 0, tz});
      grove(q.x, q.y, q.z, r.r(6, 11), fall(r), seed, true);
    }
    int k = r.i(6);
    if (k == 0) {
      vec3 q = Wd({-D + 6, 0, pool});
      m.st = S(0x8fb8c8, M_PLAIN, .5f);
      m.cyl({-D + 6, 0, pool}, {-D + 6, 1.1f, pool}, 2.6f, 2.6f, 20, false);
      m.st = S(0x3aa0c8, M_WATER, .08f);
      m.cyl({-D + 6, .9f, pool}, {-D + 6, .95f, pool}, 2.55f, 2.55f, 20);
      solid(SOL_CYL, q, {2.6f, 0, 2.6f}, 0, q.y, q.y + 1.1f, q.y + 1.1f, SF_METAL, true);
    } else if (k == 1) {
      m.st = S(0x7a6a58, M_WOOD, .8f, 0, .4f);
      m.bbox({-D + .8f, 0, 2}, {-D + 3.4f, 2.1f, 4.8f}, 4);
      roof2(m, -D + .8f, -D + 3.4f, 2, 4.8f, 2.1f, .8f, true, .2f, S(0x4a4644, M_ROOF, .95f));
      solid(SOL_BOX, Wd({-D + 2.1f, 0, 3.4f}), {1.3f, 0, 1.4f}, yaw, p.y, p.y + 2.5f, p.y + 2.5f, SF_WOOD);
    } else if (k == 2) {
      m.st = S(0xd8d8d2, M_METAL, .5f);
      for (float z : {-2.5f, 2.5f}) m.cyl({-D + 5, 0, z}, {-D + 5, 2, z}, .04f, .04f, 6, false);
      laundry(Wd({-D + 5, 1.95f, -2.5f}), Wd({-D + 5, 1.95f, 2.5f}), seed);
    }
    // fences: chain link down the side, white pickets at the street (both modular destructible props)
    if (r.chance(.7f)) {
      vec3 a = Wd({-D, 0, w * .5f}), b = Wd({-set, 0, w * .5f});
      fence(a, b, 1.25f);
    }
    if (r.chance(.4f)) {
      float a = hz + .9f, b = w * .5f - .1f;
      tileRun(PR_PICKET, Wd({-.3f, 0, a}), Wd({-.3f, 0, b}), 2.0f);
    }
  }
  // Fills a block with dwellings along all four sides. faces: bit 0 north, 1 south, 2 west, 4... east.
  void homes(const Rect &t, Rect b, int id, bool fine, int faces = 15) {
    const float D = 34, WK = 3.4f, y = NJ_Y + CURB;
    Rng r(id * 977 + 3);
    int n = 0;
    auto row = [&](float a, float c, vec3 o, vec3 d, float yaw) {
      int k = std::max(1, (int)((c - a) / 13.2f));
      float w = (c - a) / k;
      for (int i = 0; i < k; i++) {
        vec3 p = o + d * (a + (i + .5f) * w);
        vec3 mid = p - yawDir(yaw) * (D * .35f);
        int sd = id * 100 + n++;
        if (t.has(mid.x, mid.z)) lot(p, yaw, w, D, sd, fine);
      }
    };
    float x0 = b.x0 + WK, x1 = b.x1 - WK, z0 = b.z0 + WK, z1 = b.z1 - WK;
    if (faces & 1) row(x0, x1, {0, y, z0}, {1, 0, 0}, -PI / 2);
    if (faces & 2) row(x0, x1, {0, y, z1}, {1, 0, 0}, PI / 2);
    float a = z0 + (faces & 1 ? D : 0), c = z1 - (faces & 2 ? D : 0);
    if (faces & 4) row(a, c, {x0, y, 0}, {0, 0, 1}, PI);
    if (faces & 8) row(a, c, {x1, y, 0}, {0, 0, 1}, 0);
  }
  // Lot surface of asphalt with stalls. Real vehicles are spawned into these stalls via Kit::extraSpots().
  void carPark(const Rect &t, Rect b, float y, float /*full*/, int /*seed*/, bool fine, std::vector<float> rowsZ) {
    float a = std::max(b.x0, t.x0), c = std::min(b.x1, t.x1), e = std::max(b.z0, t.z0), f = std::min(b.z1, t.z1);
    if (c - a > 0 && f - e > 0) {
      MB m = mb();
      m.st = S(0x48484a, M_ASPHALT, .95f);
      m.quad({a, y + .03f, f}, {c, y + .03f, f}, {c, y + .03f, e}, {a, y + .03f, e});
    }
    if (!fine) return;
    for (size_t q = 0; q < rowsZ.size(); q++)
      for (float x = b.x0 + 2; x < b.x1 - 4.6f; x += 3.15f) {
        if (!t.has(x + 1.55f, rowsZ[q])) continue;
        line(x, rowsZ[q] - 2.6f, x, rowsZ[q] + 2.6f, .1f, 0xe0dccf, y + .042f);
      }
  }
  void poleSign(vec3 p, float yaw, float w, float h, vec4 uv, float up, bool fine) {
    MB m = mb();
    m.X = mAt(p, yaw);
    m.st = S(0x8a9092, M_METAL, .5f);
    for (float s : {-w * .3f, w * .3f}) m.cyl({s, 0, 0}, {s, up, 0}, .13f, .13f, fine ? 8 : 4, false);
    m.st = S(0x2a2c30, M_METAL, .5f);
    m.box({0, up + h * .5f, 0}, {w * .5f + .12f, h * .5f + .12f, .24f});
    decal(m, {-w * .5f, up, .25f}, {w, 0, 0}, {0, h, 0}, uv, .45f);
    decal(m, {w * .5f, up, -.25f}, {-w, 0, 0}, {0, h, 0}, uv, .45f);
    if (fine)
      for (float s : {-w * .3f, w * .3f}) {
        vec3 q = xform(m.X, {s, 0, 0});
        solid(SOL_CYL, q, {.13f, 0, .13f}, 0, p.y, p.y + up, p.y + up, SF_METAL, true);
      }
  }

  // ---- places with a name ----
  void tollPlaza(const Rect &t, bool fine) {
    const float Y = NJ_Y, X = TOLL_X;
    if (!t.has(X, BR_Z)) return;
    MB m = mb();
    const Finish isl = S(0xb8b0a0, M_STONE, .85f, 0, 1);
    for (float o : {-17.1f, -11.5f, -6.1f, 0.f, 6.1f, 11.5f, 17.1f}) {
      float z = BR_Z + o;
      m.st = isl;
      m.bbox({X - 13, Y, z - .8f}, {X + 13, Y + .28f, z + .8f}, 4);
      if (fine) {
        solidBox({X - 13, Y - .2f, z - .8f}, {X + 13, Y + .28f, z + .8f}, SF_CONCRETE, true);
        for (float s : {-1.f, 1.f}) {
          rail({{X - 13, Y + .3f, z + s * .8f}, {X + 13, Y + .3f, z + s * .8f}}, SF_CONCRETE, "Toll Island");
          prop(PR_TOLL_BOLLARD, {X + s * 12.3f, Y + .28f, z});
        }
      }
      if (o == 0 || fabsf(o) > 17) {
        m.st = S(0x2c6a4a, M_METAL, .5f);
        m.cyl({X, Y, z}, {X, Y + 5.6f, z}, .22f, .22f, fine ? 10 : 5, false);
        if (fine) solid(SOL_CYL, {X, 0, z}, {.22f, 0, .22f}, 0, Y, Y + 5.6f, Y + 5.6f, SF_METAL, true);
        continue;
      }
      m.st = S(0x2c6a4a, M_METAL, .5f);
      m.bbox({X - 1.5f, Y + .28f, z - .62f}, {X + 1.5f, Y + 1.25f, z + .62f}, 4);
      m.st = S(0x24343a, M_METAL, .12f, 0, .85f);
      m.bbox({X - 1.42f, Y + 1.25f, z - .56f}, {X + 1.42f, Y + 2.3f, z + .56f}, 12);
      m.st = S(0x2c6a4a, M_METAL, .5f);
      m.bbox({X - 1.6f, Y + 2.3f, z - .7f}, {X + 1.6f, Y + 2.6f, z + .7f});
      m.cyl({X, Y + 2.6f, z}, {X, Y + 5.6f, z}, .16f, .16f, fine ? 8 : 4, false);
      if (fine) {
        solidBox({X - 1.5f, Y, z - .62f}, {X + 1.5f, Y + 2.6f, z + .62f}, SF_METAL);
        m.st = S(0xffd890, M_GLOW, .5f, .3f);
        m.box({X, Y + 2.24f, z}, {1.1f, .03f, .3f});
      }
    }
    m.st = S(0xe4e0d4, M_PLAIN, .6f);
    m.bbox({X - 6.5f, Y + 5.6f, BR_Z - 19.6f}, {X + 6.5f, Y + 6.7f, BR_Z + 19.6f});
    m.st = S(0x2c6a4a, M_PLAIN, .6f);
    m.bbox({X - 6.6f, Y + 5.55f, BR_Z - 19.7f}, {X + 6.6f, Y + 5.9f, BR_Z + 19.7f});
    if (fine) solidBox({X - 6.5f, Y + 5.6f, BR_Z - 19.6f}, {X + 6.5f, Y + 6.7f, BR_Z + 19.6f}, SF_METAL);
    for (int s = 0; s < 2; s++) {
      float x = X + (s ? -6.62f : 6.62f);
      sign({x, Y + 6.8f, BR_Z + (s ? -13.f : 13.f)}, {0, 0, s ? 26.f : -26.f}, {0, 1.6f, 0}, tRoad[2], .25f);
      m.st = S(0x2a2c30, M_METAL, .5f);
      m.box({X + (s ? -6.5f : 6.5f), Y + 7.6f, BR_Z}, {.08f, .84f, 13.1f});
    }
    if (!fine) return;
    for (float o : {-14.2f, -8.8f, -3.4f, 3.4f, 8.8f, 14.2f}) {
      bool w = o < 0;
      float x = X + (w ? 6.55f : -6.55f);
      sign({x + (w ? .02f : -.02f), Y + 4.75f, BR_Z + o + (w ? 1.3f : -1.3f)}, {0, 0, w ? -2.6f : 2.6f}, {0, .8f, 0}, tRoad[fabsf(o) < 5 ? 3 : 4], .4f);
      bool cash = fabsf(o) < 5;
      m.st = S(cash ? 0xff3018 : 0x18e060, M_GLOW, .5f, .8f);
      m.box({x, Y + 5.2f, BR_Z + o + (w ? -1.7f : 1.7f)}, {.05f, .16f, .16f});
      if (cash)
        prop(PR_TOLLARM, {X + (w ? -2.6f : 2.6f), Y + .28f, BR_Z + o + (w ? 1.95f : -1.95f)}, w ? PI : 0);
      else {
        vec3 q{X + (w ? -2.6f : 2.6f), Y + .28f, BR_Z + o + (w ? 1.95f : -1.95f)};
        m.st = S(0xf2b01a, M_METAL, .5f);
        m.box(q + vec3{0, .55f, 0}, {.16f, .55f, .16f});
        for (int i = 0; i < 8; i++) {
          m.st = S(i & 1 ? 0xf4f0e6 : 0xc81e1e, M_PLAIN, .5f);
          m.box(q + vec3{0, 1.2f + (i + .5f) * ARM_L / 8, 0}, {.03f, ARM_L / 16, .06f});
        }
      }
      m.st = S(0xfff0c8, M_GLOW, .5f, .25f);
      m.box({X, Y + 5.52f, BR_Z + o}, {3, .04f, .14f});
      for (int k = 0; k < 6; k++) {
        float q = X + (w ? 1 : -1) * (18.f + k * 1.3f);
        line(q, BR_Z + o - 1.6f, q, BR_Z + o + 1.6f, .28f, 0xe0dccf, Y + .012f);
      }
      line(X - 50, BR_Z + o + 2.7f, X - 15, BR_Z + o + 2.7f, .1f, 0xe0dccf, Y + .012f);
      line(X + 15, BR_Z + o + 2.7f, X + 50, BR_Z + o + 2.7f, .1f, 0xe0dccf, Y + .012f);
    }
    for (float s : {-1.f, 1.f})
      for (float q : {-1.f, 1.f}) line(X + s * 15, BR_Z + q * .3f, X + s * 60, BR_Z + q * .3f, .12f, 0xd8a81c, Y + .012f);
  }
  static constexpr float ARM_L = 3.7f;
  void tollArm() {
    MB m = mb();
    m.st = S(0xf2b01a, M_METAL, .5f);
    m.box({0, .55f, 0}, {.16f, .55f, .16f});
    for (int i = 0; i < 8; i++) {
      m.st = S(i & 1 ? 0xf4f0e6 : 0xc81e1e, M_PLAIN, .5f);
      float a = i * ARM_L / 8, b = (i + 1) * ARM_L / 8;
      m.box({0, .98f, -(a + b) * .5f}, {.03f, .06f, (b - a) * .5f});
    }
    solid(SOL_BOX, {0, 0, 0}, {.16f, 0, .16f}, 0, 0, 1.1f, 1.1f, SF_METAL, true);
    solid(SOL_BOX, {0, 0, -ARM_L * .5f}, {.05f, 0, ARM_L * .5f}, 0, .85f, 1.05f, 1.05f, SF_WOOD, true);
  }

  void gasStation(const Rect &t, vec3 c, bool fine) {  // canopy, four pumps, a small shop; the forecourt opens to the south and east
    if (!t.has(c.x, c.z)) return;
    const float y = c.y;
    MB m = mb();
    m.st = S(0x55565a, M_ASPHALT, .95f);
    m.quad({c.x - 20, y + .025f, c.z + 17}, {c.x + 20, y + .025f, c.z + 17}, {c.x + 20, y + .025f, c.z - 17}, {c.x - 20, y + .025f, c.z - 17});
    blk({c.x - 11, y + 4.8f, c.z - 2}, {c.x + 11, y + 5.9f, c.z + 12}, S(0xf0ece2, M_PLAIN, .5f), fine, SF_METAL, 0);
    m.st = S(0xd8301f, M_PLAIN, .5f);
    m.bbox({c.x - 11.1f, y + 5.1f, c.z - 2.1f}, {c.x + 11.1f, y + 5.5f, c.z + 12.1f});
    for (int s = 0; s < 2; s++) sign({c.x + (s ? 5.f : -5.f), y + 5.0f, c.z + (s ? -2.12f : 12.12f)}, {s ? -10.f : 10.f, 0, 0}, {0, .95f, 0}, tTown[0], .5f);
    for (float x : {-6.5f, 6.5f})
      for (float z : {1.5f, 8.5f}) {
        vec3 q{c.x + x, y, c.z + z};
        m.st = S(0xe0dcd0, M_METAL, .5f);
        m.box({q.x, y + 2.4f, q.z}, {.16f, 2.4f, .16f}, 12);
        if (fine) {
          m.st = S(0xb8b0a0, M_STONE, .8f, 0, 1);
          m.bbox({q.x - 2.2f, y, q.z - .55f}, {q.x + 2.2f, y + .16f, q.z + .55f}, 4);
          solidBox({q.x - 2.2f, y, q.z - .55f}, {q.x + 2.2f, y + .16f, q.z + .55f}, SF_CONCRETE, true);
          for (float s : {-1.2f, 1.2f}) prop(PR_GASPUMP, {q.x + s, y + .16f, q.z});
        }
      }
    blk({c.x - 9, y, c.z - 15}, {c.x + 9, y + 3.89f, c.z - 7}, S(0xe8e4d8, M_PLAIN, .6f), fine);
    m.st = S(0xd8301f, M_PLAIN, .5f);
    m.bbox({c.x - 9.1f, y + 3.1f, c.z - 15.1f}, {c.x + 9.1f, y + 3.9f, c.z - 6.9f}, 4);
    sign({c.x - 5, y + 3.15f, c.z - 6.86f}, {10, 0, 0}, {0, .68f, 0}, tTown[1], .5f);
    m.st = S(0xffffff, M_WINDOW, .1f);
    m.quadUV({c.x - 8, y + .5f, c.z - 6.97f}, {c.x + 5, y + .5f, c.z - 6.97f}, {c.x + 5, y + 2.8f, c.z - 6.97f}, {c.x - 8, y + 2.8f, c.z - 6.97f},
             {400, .4f, 413, 2.7f});
    poleSign({c.x + 17, y, c.z + 13}, 0, 4, 3, tTown[2], 5.2f, fine);
    if (fine) {
      MB q = facade({c.x + 6, y, c.z - 7}, {1, 0, 0}, {0, 0, 1});
      steelDoor(q, .5f, 0);
      m.st = S(0x9ad0ff, M_PLAIN, .4f);
      m.bbox({c.x - 11.5f, y, c.z - 9}, {c.x - 9.4f, y + 1.8f, c.z - 7.8f}, 4);
      solidBox({c.x - 11.5f, y, c.z - 9}, {c.x - 9.4f, y + 1.8f, c.z - 7.8f}, SF_METAL, true);
      prop(PR_PHONE, {c.x + 12, y, c.z - 9}, PI / 2);
      prop(PR_TRASH, {c.x + 3, y, c.z - 5.6f});
      prop(PR_DUMPSTER, {c.x - 15, y, c.z - 13});
      m.st = S(0xffe8c0, M_GLOW, .5f, .5f);
      for (float x : {-6.f, 0.f, 6.f})
        for (float z : {2.f, 8.f}) m.box({c.x + x, y + 4.78f, c.z + z}, {.6f, .03f, .3f});
    }
  }
  void motel(const Rect &t, vec3 c, bool fine) {  // two storeys of doors round a pool, and a sign that can be read from the bridge
    if (!t.has(c.x, c.z)) return;
    const float y = c.y, W2 = 28, D2 = 8;
    MB m = mb();
    m.st = S(0x48484a, M_ASPHALT, .95f);
    m.quad({c.x - 34, y + .025f, c.z + 32}, {c.x + 34, y + .025f, c.z + 32}, {c.x + 34, y + .025f, c.z - 12}, {c.x - 34, y + .025f, c.z - 12});
    blk({c.x - W2, y, c.z - D2}, {c.x + W2, y + 6.2f, c.z}, S(0xe8d8b8, M_PLAIN, .8f), fine);
    blk({c.x - W2 - 8, y, c.z - D2}, {c.x - W2, y + 6.2f, c.z + 24}, S(0xe8d8b8, M_PLAIN, .8f), fine);
    m.st = S(0x2f7a86, M_PLAIN, .6f);
    m.bbox({c.x - W2 - 8.6f, y + 6.2f, c.z - D2 - .6f}, {c.x + W2 + .6f, y + 6.6f, c.z + 1.9f});
    m.bbox({c.x - W2 - 8.6f, y + 6.2f, c.z + 1.9f}, {c.x - W2 + 1.9f, y + 6.6f, c.z + 24.6f});
    m.st = S(0xb8b0a0, M_STONE, .8f, 0, 1);
    m.bbox({c.x - W2, y + 2.95f, c.z}, {c.x + W2, y + 3.15f, c.z + 1.6f});
    m.bbox({c.x - W2, y + 2.95f, c.z + 1.6f}, {c.x - W2 + 1.6f, y + 3.15f, c.z + 24});
    if (fine) {
      solidBox({c.x - W2, y + 2.95f, c.z}, {c.x + W2, y + 3.15f, c.z + 1.6f}, SF_CONCRETE, true);
      solidBox({c.x - W2, y + 2.95f, c.z + 1.6f}, {c.x - W2 + 1.6f, y + 3.15f, c.z + 24}, SF_CONCRETE, true);
      auto bal = [&](vec3 a, vec3 b) {
        m.st = S(0x2f7a86, M_METAL, .5f);
        strut(m, a + vec3{0, 1, 0}, b + vec3{0, 1, 0}, .06f, .06f);
        strut(m, a + vec3{0, .5f, 0}, b + vec3{0, .5f, 0}, .04f, .04f);
        float L = len(b - a);
        for (float s = 0; s <= L; s += 3.5f) {
          vec3 p = lerp(a, b, s / L);
          m.cyl(p - vec3{0, 3.1f, 0}, p + vec3{0, 3.1f, 0}, .05f, .05f, 6, false);
        }
        rail({a + vec3{0, 1.04f, 0}, b + vec3{0, 1.04f, 0}}, SF_METAL, "Motel Balcony");
        vec3 d = b - a;
        solid(SOL_BOX, (a + b) * .5f, {len(d) * .5f, 0, .05f}, atan2f(d.z, d.x), a.y, a.y + 1, a.y + 1, SF_METAL, true);
      };
      bal({c.x - W2 + 1.6f, y + 3.15f, c.z + 1.6f}, {c.x + W2 - 4, y + 3.15f, c.z + 1.6f});
      bal({c.x - W2 + 1.6f, y + 3.15f, c.z + 1.6f}, {c.x - W2 + 1.6f, y + 3.15f, c.z + 24});
      vec3 a{c.x + W2 + 3.2f, y, c.z + .8f}, b{c.x + W2 - 2.8f, y + 3.15f, c.z + .8f};
      for (int i = 0; i < 15; i++) {
        vec3 p = lerp(a, b, (i + .5f) / 15);
        m.st = S(0xb8b0a0, M_STONE, .8f);
        m.box(p, {.21f, .06f, .75f});
      }
      slope(a, b, .75f, .1f, .05f, SF_CONCRETE, true);
    }
    for (int f = 0; f < 2; f++) {
      for (int i = 0; i < 12; i++) {
        float x = c.x - W2 + 3 + i * 4.4f;
        MB q = facade({x, y + f * 3.15f, c.z}, {1, 0, 0}, {0, 0, 1});
        if (fine) {
          q.st = S(i % 3 ? 0xd86a3a : 0x2f7a86, M_PLAIN, .6f);
          q.bbox({0, 0, 0}, {.95f, 2.1f, .05f}, 16);
        }
        q.st = S(0xffffff, M_WINDOW, .1f);
        q.quadUV({1.3f, .7f, .03f}, {3.4f, .7f, .03f}, {3.4f, 2.1f, .03f}, {1.3f, 2.1f, .03f}, {i * 3.1f + f * 50, .9f, i * 3.1f + 2.1f + f * 50, 2.3f});
      }
      for (int i = 0; i < 5; i++) {
        MB q = facade({c.x - W2, y + f * 3.15f, c.z + 22 - i * 4.4f}, {0, 0, -1}, {1, 0, 0});
        if (fine) {
          q.st = S(i % 3 ? 0xd86a3a : 0x2f7a86, M_PLAIN, .6f);
          q.bbox({0, 0, 0}, {.95f, 2.1f, .05f}, 16);
        }
        q.st = S(0xffffff, M_WINDOW, .1f);
        q.quadUV({1.3f, .7f, .03f}, {3.4f, .7f, .03f}, {3.4f, 2.1f, .03f}, {1.3f, 2.1f, .03f}, {i * 3.1f + f * 50 + 90, .9f, i * 3.1f + 92.1f + f * 50, 2.3f});
      }
    }
    m.st = S(0x3aa0c8, M_WATER, .06f);
    m.quad({c.x + 2, y + .05f, c.z + 26}, {c.x + 14, y + .05f, c.z + 26}, {c.x + 14, y + .05f, c.z + 19}, {c.x + 2, y + .05f, c.z + 19});
    m.st = S(0xe4dcc8, M_PAVER, .9f);
    m.quad({c.x - 1, y + .035f, c.z + 29}, {c.x + 17, y + .035f, c.z + 29}, {c.x + 17, y + .035f, c.z + 16}, {c.x - 1, y + .035f, c.z + 16});
    poleSign({c.x + 26, y, c.z + 27}, .0f, 7.5f, 5.6f, tTown[3], 7.5f, fine);
    if (!fine) return;
    fence({c.x - 1, y, c.z + 16}, {c.x + 17, y, c.z + 16}, 1.2f);
    fence({c.x + 17, y, c.z + 16}, {c.x + 17, y, c.z + 29}, 1.2f);
    for (int i = 0; i < 4; i++) {
      m.st = S(i & 1 ? 0xf2efe8 : 0x2f7a86, M_CLOTH, .7f);
      m.box({c.x + 3 + i * 3.2f, y + .35f, c.z + 28}, {.35f, .04f, .9f});
    }
  }
  void diner(const Rect &t, vec3 c, bool fine) {  // stainless steel railway-car diner with neon bands
    if (!t.has(c.x, c.z)) return;
    const float y = c.y;
    MB m = mb();
    const float L = 12, D = 5.2f;
    m.st = S(0xb0a898, M_STONE, .8f, 0, .5f);
    m.bbox({c.x - L, y, c.z - D}, {c.x + L, y + .55f, c.z + D}, 4);
    m.st = S(0xc8ccd0, M_METAL, .22f, 0, .95f);
    m.bbox({c.x - L, y + .55f, c.z - D}, {c.x + L, y + 1.45f, c.z + D}, 12);
    m.st = S(0xffffff, M_WINDOW, .1f);
    auto W4 = [&](vec3 o, vec3 r, vec3 n, float w, float u) {
      MB q = facade(o, r, n);
      q.st = S(0xffffff, M_WINDOW, .1f);
      q.quadUV({0, 1.45f, 0}, {w, 1.45f, 0}, {w, 2.75f, 0}, {0, 2.75f, 0}, {u, 1, u + w, 2.3f});
      if (fine) {
        q.st = S(0xc8ccd0, M_METAL, .22f, 0, .95f);
        for (float x = 0; x <= w; x += w / roundf(w / 1.9f)) q.bbox({x - .07f, 1.45f, 0}, {x + .07f, 2.75f, .05f}, 16);
      }
    };
    W4({c.x - L, y, c.z + D}, {1, 0, 0}, {0, 0, 1}, L * 2, 500);
    W4({c.x + L, y, c.z - D}, {-1, 0, 0}, {0, 0, -1}, L * 2, 540);
    W4({c.x + L, y, c.z + D}, {0, 0, -1}, {1, 0, 0}, D * 2, 580);
    W4({c.x - L, y, c.z - D}, {0, 0, 1}, {-1, 0, 0}, D * 2, 600);
    m.st = S(0xc8ccd0, M_METAL, .22f, 0, .95f);
    m.bbox({c.x - L - .3f, y + 2.75f, c.z - D - .3f}, {c.x + L + .3f, y + 3.6f, c.z + D + .3f});
    m.st = S(0xb01c2c, M_PLAIN, .4f);
    m.bbox({c.x - L - .34f, y + 2.95f, c.z - D - .34f}, {c.x + L + .34f, y + 3.1f, c.z + D + .34f}, 12);
    m.st = S(0xff5080, M_GLOW, .5f, .7f);
    for (float q : {2.8f, 3.5f}) m.bbox({c.x - L - .37f, y + q, c.z - D - .37f}, {c.x + L + .37f, y + q + .05f, c.z + D + .37f}, 12);
    m.st = S(0xc8ccd0, M_METAL, .3f, 0, .8f);
    m.bbox({c.x - L + 1, y + 3.6f, c.z - D + 1}, {c.x + L - 1, y + 4.0f, c.z + D - 1}, 4);
    sign({c.x - 8, y + 3.7f, c.z + D + .3f}, {16, 0, 0}, {0, 2.0f, 0}, tTown[4], .8f);
    sign({c.x + L + .3f, y + 3.7f, c.z + 4.5f}, {0, 0, -9}, {0, 1.15f, 0}, tTown[4], .8f);
    blk({c.x - L - 6, y, c.z - D - 6}, {c.x + L, y + 3.4f, c.z - D}, S(0xd8d0c0, M_CORRUGATE, .7f), fine);
    {
      MB q = facade({c.x + L, y, c.z - D - 6}, {-1, 0, 0}, {0, 0, -1});
      sign({c.x + L - 3, y + .5f, c.z - D - 6.02f}, {-9.8f, 0, 0}, {0, 2.8f, 0}, tTown[30], .02f);
      if (fine) {
        q.st = S(0xb01c2c, M_PLAIN, .5f);
        q.bbox({0, 3.0f, 0}, {30, 3.25f, .05f}, 16);
        steelDoor(q, 16, 0);
        meters(q, 19, 1);
        for (float x : {21.f, 24.5f}) {
          q.st = S(0x9aa0a2, M_METAL, .4f, 0, .8f);
          q.bbox({x, 1.7f, 0}, {x + 1.3f, 2.5f, .35f}, 16);
          q.st = S(0x24282a, M_METAL, .6f);
          q.bbox({x + .1f, 1.8f, .35f}, {x + 1.2f, 2.4f, .37f}, 16);
        }
        m.st = S(0x9aa0a2, M_METAL, .4f, 0, .8f);
        for (float x : {-9.f, -2.f, 5.f}) {
          m.cyl({c.x + x, y + 3.4f, c.z - D - 3}, {c.x + x, y + 4.3f, c.z - D - 3}, .4f, .4f, 14);
          m.cyl({c.x + x, y + 4.3f, c.z - D - 3}, {c.x + x, y + 4.55f, c.z - D - 3}, .62f, .3f, 14);
        }
      }
    }
    if (fine) {
      solidBox({c.x - L - .3f, y, c.z - D - .3f}, {c.x + L + .3f, y + 3.7f, c.z + D + .3f}, SF_METAL);
      m.st = S(0xb0a898, M_STONE, .8f, 0, .5f);
      for (int i = 0; i < 3; i++) m.bbox({c.x - 1.6f, y, c.z + D}, {c.x + 1.6f, y + .55f * (i + 1) / 3, c.z + D + .35f * (3 - i)}, 4);
      solid(SOL_WEDGE, {c.x, 0, c.z + D + .52f}, {.52f, 0, 1.6f}, -PI / 2, y, y, y + .55f, SF_CONCRETE, true);
      prop(PR_NEWSBOX, {c.x + 3, y, c.z + D + 1.4f}, PI / 2);
      prop(PR_DUMPSTER, {c.x - L - 8, y, c.z - D - 3});
      prop(PR_BENCH, {c.x - 5, y, c.z + D + 1.2f}, 0);
    }
  }
  void carWash(const Rect &t, vec3 c, bool fine) {  // a tunnel one can really drive through, along x
    if (!t.has(c.x, c.z)) return;
    const float y = c.y;
    MB m = mb();
    const float L = 15;
    for (float s : {-1.f, 1.f}) {
      float a = c.z + s * 2.7f, b = c.z + s * 5.2f;
      blk({c.x - L, y, std::min(a, b)}, {c.x + L, y + 4.4f, std::max(a, b)}, S(s > 0 ? 0xf2f2ee : 0xe4ecf0, M_PLAIN, .5f), fine);
    }
    blk({c.x - L, y + 3.6f, c.z - 2.7f}, {c.x + L, y + 4.4f, c.z + 2.7f}, S(0xf2f2ee, M_PLAIN, .5f), fine, SF_CONCRETE, 0);
    m.st = S(0x1f5fb0, M_PLAIN, .5f);
    m.bbox({c.x - L - .1f, y + 3.7f, c.z - 5.3f}, {c.x + L + .1f, y + 4.3f, c.z + 5.3f}, 4);
    panes({c.x - L, y, c.z + 5.2f}, {1, 0, 0}, {0, 0, 1}, L * 2, 8, 1, 2.8f, 1.7f, 1, 3, 610);
    board({c.x + L + .12f, y + 4.4f, c.z + 6}, {0, 0, -12}, {0, 2.2f, 0}, tTown[5], .4f);
    board({c.x - 6, y + 4.4f, c.z + 5.3f}, {12, 0, 0}, {0, 2.2f, 0}, tTown[5], .4f);
    for (float s : {-1.f, 1.f}) {
      m.st = S(0x2a2c30, M_METAL);
      m.box({c.x + s * 6, y + 5.4f, c.z + 5.2f}, {.05f, 1.1f, .05f});
    }
    if (!fine) return;
    for (float x : {-9.f, -4.f, 1.f, 6.f})
      for (float s : {-1.f, 1.f}) {
        m.st = S((int)x & 1 ? 0x2a6ad0 : 0xd03a3a, M_CLOTH, .9f);
        m.cyl({c.x + x, y + .3f, c.z + s * 2.2f}, {c.x + x, y + 2.8f, c.z + s * 2.2f}, .55f, .55f, 12);
      }
    m.st = S(0x2a6ad0, M_CLOTH, .9f);
    for (float x : {-13.5f, 12.f})
      for (float z = -2.5f; z < 2.6f; z += .32f) m.box({c.x + x, y + 2.5f, c.z + z}, {.02f, 1.1f, .14f});
    m.st = S(0x8a9092, M_METAL, .4f);
    m.box({c.x, y + .03f, c.z - 1.6f}, {L, .03f, .06f});
  }
  // Row of shops under one roof, facing +z, with an arcade in front.
  void stripMall(const Rect &t, vec3 c, float w, bool fine) {
    if (!t.has(c.x, c.z)) return;
    const float y = c.y, D = 18;
    MB m = mb();
    blk({c.x - w * .5f, y, c.z - D}, {c.x + w * .5f, y + 5.4f, c.z}, S(0xc8b498, M_STONE, .9f, 0, .5f), fine);
    m.st = S(0x8a4a38, M_PLAIN, .7f);
    m.bbox({c.x - w * .5f - .3f, y + 3.6f, c.z}, {c.x + w * .5f + .3f, y + 5.9f, c.z + 3.4f});
    if (fine) solidBox({c.x - w * .5f - .3f, y + 3.6f, c.z}, {c.x + w * .5f + .3f, y + 5.9f, c.z + 3.4f}, SF_CONCRETE, true);
    int n = 7;
    float bw = w / n;
    for (int i = 0; i < n; i++) {
      float x = c.x - w * .5f + i * bw;
      MB q = facade({x, y, c.z}, {1, 0, 0}, {0, 0, 1});
      q.st = S(0xffffff, M_WINDOW, .1f);
      q.quadUV({.5f, .4f, .04f}, {bw - 2.2f, .4f, .04f}, {bw - 2.2f, 3.1f, .04f}, {.5f, 3.1f, .04f}, {i * 31.f + 700, .4f, i * 31.f + 700 + bw - 2.7f, 3.1f});
      sign({x + bw * .08f, y + 3.9f, c.z + 3.44f}, {bw * .84f, 0, 0}, {0, bw * .84f * .16f, 0}, tTown[8 + i], .45f);
      if (fine) {
        q.st = S(0x3a4a50, M_METAL, .4f);
        q.bbox({bw - 1.7f, 0, 0}, {bw - .6f, 2.5f, .06f}, 16);
        m.st = S(0xd8ccb4, M_STONE, .85f, 0, 1);
        m.bbox({x - .25f, y, c.z + 2.7f}, {x + .25f, y + 3.6f, c.z + 3.2f}, 12);
        solidBox({x - .25f, y, c.z + 2.7f}, {x + .25f, y + 3.6f, c.z + 3.2f}, SF_CONCRETE, true);
        if (i % 2)
          prop(PR_TRASH, {x + 1.2f, y, c.z + 2.2f});
        else
          prop(PR_BENCH, {x + bw * .4f, y, c.z + 1.0f}, 0);
        m.st = S(0x9a9f9f, M_METAL, .5f);
        m.box({x + bw * .5f, y + 5.9f, c.z - 8}, {1.1f, .55f, .9f});
      }
    }
    if (fine) {
      m.st = S(0xb8b0a0, M_SIDEWALK, .9f);
      m.bbox({c.x - w * .5f, y, c.z}, {c.x + w * .5f, y + .14f, c.z + 3.6f}, 4);
      solidBox({c.x - w * .5f, y, c.z}, {c.x + w * .5f, y + .14f, c.z + 3.6f}, SF_CONCRETE);
      rail({{c.x - w * .5f, y + .15f, c.z + 3.6f}, {c.x + w * .5f, y + .15f, c.z + 3.6f}}, SF_CONCRETE, "Mall Curb");
      for (int i = 0; i < 3; i++) prop(PR_DUMPSTER, {c.x - w * .3f + i * w * .3f, y, c.z - D - 1.6f});
    }
  }
  // Two- and three-storey brick shops shoulder to shoulder. o: left end of the front, r: along the front, n: toward the street.
  void mainStreet(const Rect &t, vec3 o, vec3 r, vec3 n, float L, int seed, bool fine) {
    Rng g(seed);
    float s = 0;
    int k = 0;
    while (s < L - 5) {
      float w = std::min(L - s, g.r(8, 11.5f));
      int fl = 2 + g.i(2), sty = g.i(4);
      unsigned c = (const unsigned[]){0x8a4a38, 0xa8785a, 0x6a4a42, 0xb8a080}[sty];
      vec3 a = o + r * s, mid = a + r * (w * .5f) - n * 6;
      s += w;
      k++;
      if (!t.has(mid.x, mid.z)) {
        continue;
      }
      float h = 4.2f + (fl - 1) * 3.4f;
      vec3 p1 = a + r * (w - .02f), p2 = p1 - n * 15.f, p3 = a - n * 15.f;
      auto wallq = [&](vec3 u, vec3 v, Finish f) {
        MB m = mb();
        m.st = f;
        m.quad(u, v, v + vec3{0, h, 0}, u + vec3{0, h, 0});
      };
      Finish br = S(c, M_BRICK, .9f, 0, .6f);
      if (fine) {
        MB m = facade(a, r, n);
        m.st = br;
        m.quad({0, 4.2f, 0}, {w, 4.2f, 0}, {w, h, 0}, {0, h, 0});
        flatWall(m, 0, .2f, 0, 4.2f);  // the brick beside and above the shopfront
        flatWall(m, w - .2f, w, 0, 4.2f);
        flatWall(m, .2f, w - .2f, 4.f, 4.2f);
        storefront(m, .2f, w - .4f, (seed + k * 5) % 21, 4.0f, 0xd8ccb0, g, g.chance(.15f));
      } else {
        wallq(a, p1, br);
        MB m = facade(a, r, n);
        decal(m, {.5f, 3.0f, .05f}, {w - 1, 0, 0}, {0, 1, 0}, tShop[shopArt((seed + k * 5) % 21)], .2f);
        m.st = S(0x24343a, M_METAL, .1f, 0, .8f);
        m.quad({.6f, .5f, .04f}, {w - .6f, .5f, .04f}, {w - .6f, 2.8f, .04f}, {.6f, 2.8f, .04f});
      }
      wallq(p1, p2, br);
      wallq(p2, p3, br);
      wallq(p3, a, br);
      panes(a + vec3{0, 4.2f, 0}, r, n, w, (int)(w / 2.6f), fl - 1, 1.15f, 1.8f, .85f, 3.4f, seed + k, fine ? 0xd8ccb0 : 0);
      panes(p2, r * -1.f, n * -1.f, w, 3, fl, 1.1f, 1.6f, 1, 3.4f, seed + k + 40);
      MB m = mb();
      m.st = S(0x55504a, M_ROOF, .95f);
      vec3 u{0, h, 0};
      m.quad(a + u, p1 + u, p2 + u, p3 + u);
      {
        MB q = facade(a, r, n);
        q.st = S(sty & 1 ? 0xc8bfa8 : c, M_STONE, .8f, 0, 1);
        q.bbox({0, h - .5f, -.2f}, {w, h + .55f, .3f});
      }
      if (fine) {
        vec3 lo{std::min({a.x, p1.x, p2.x, p3.x}), a.y - .3f, std::min({a.z, p1.z, p2.z, p3.z})},
            hi{std::max({a.x, p1.x, p2.x, p3.x}), a.y + h, std::max({a.z, p1.z, p2.z, p3.z})};
        solidBox(lo, hi, SF_BRICK);
        if (g.chance(.3f)) {
          vec3 q = mid + vec3{0, h, 0};
          waterTower(q, .8f);
        }
      }
    }
  }
  void church(const Rect &t, vec3 c, bool fine) {  // brown stone, a square tower with a green spire on the street side
    if (!t.has(c.x, c.z)) return;
    const float y = c.y;
    MB m = mb();
    const Finish br = S(0x7a5a46, M_STONE, .95f, 0, .6f), tr = S(0xb8a88c, M_STONE, .85f, 0, 1);
    blk({c.x - 26, y, c.z - 9}, {c.x + 8, y + 9, c.z + 9}, br, fine);
    roof2(m, c.x - 26, c.x + 8, c.z - 9, c.z + 9, y + 9, 9, true, .5f, S(0x3c4a4a, M_ROOF, .9f));
    m.st = br;
    m.quad({c.x + 8, y + 9, c.z + 9}, {c.x + 8, y + 9, c.z - 9}, {c.x + 8, y + 18, c.z}, {c.x + 8, y + 18, c.z});
    m.quad({c.x - 26, y + 9, c.z - 9}, {c.x - 26, y + 9, c.z + 9}, {c.x - 26, y + 18, c.z}, {c.x - 26, y + 18, c.z});
    blk({c.x + 4, y, c.z + 9}, {c.x + 11, y + 23, c.z + 16}, br, fine);
    m.st = tr;
    m.bbox({c.x + 3.7f, y + 22.4f, c.z + 8.7f}, {c.x + 11.3f, y + 23.2f, c.z + 16.3f});
    m.st = S(0x4f8a72, M_ROOF, .8f);
    lathe(m, {c.x + 7.5f, y + 23.2f, c.z + 12.5f}, {0, 1, 0}, {{4.6f, 0}, {.08f, 17}}, 8);
    if (fine) {
      solidBox({c.x + 5.2f, y + 23, c.z + 10.2f}, {c.x + 9.8f, y + 33, c.z + 14.8f}, SF_METAL);
      solidBox({c.x + 6.4f, y + 33, c.z + 11.4f}, {c.x + 8.6f, y + 40.5f, c.z + 13.6f}, SF_METAL);
    }
    m.st = S(0xd8b04a, M_METAL, .3f, 0, .9f);
    m.box({c.x + 7.5f, y + 41.2f, c.z + 12.5f}, {.07f, 1.2f, .07f});
    m.box({c.x + 7.5f, y + 41.6f, c.z + 12.5f}, {.07f, .07f, .55f});
    m.st = S(0x1c2226, M_PLAIN, .9f);
    for (float s : {-1.f, 1.f}) {
      m.box({c.x + 7.5f + s * 3.52f, y + 19, c.z + 12.5f}, {.02f, 2, 1});
      m.box({c.x + 7.5f, y + 19, c.z + 12.5f + s * 3.52f}, {1, 2, .02f});
    }
    for (int s = 0; s < 2; s++) {
      MB q = facade({s ? c.x + 6 : c.x - 25, y, c.z + (s ? -9.02f : 9.02f)}, {s ? -1.f : 1.f, 0, 0}, {0, 0, s ? -1.f : 1.f});
      for (int i = 0; i < 6; i++) {
        float x = 1.5f + i * 5;
        if (!s && i > 4) continue;
        q.st = tr;
        if (fine) q.bbox({x - .2f, 1.8f, 0}, {x + 1.9f, 7.2f, .06f}, 16);
        static const unsigned gc[] = {0x8a2a3a, 0x2a4a8a, 0x3a7a4a, 0xc89a2a};
        for (int j = 0; j < 4; j++) {
          q.st = S(gc[(i + j) & 3], M_GLOW, .3f, .06f);
          q.quad({x, 2 + j * 1.25f, .08f}, {x + 1.7f, 2 + j * 1.25f, .08f}, {x + 1.7f, 3.2f + j * 1.25f, .08f}, {x, 3.2f + j * 1.25f, .08f});
        }
      }
    }
    m.st = S(0x7a3a8a, M_GLOW, .3f, .1f);
    {
      MB q = facade({c.x + 8.05f, y + 10.5f, c.z}, {0, 0, -1}, {1, 0, 0});
      q.st = tr;
      q.cyl({0, 1.5f, 0}, {0, 1.5f, .1f}, 2.7f, 2.7f, fine ? 24 : 10);
      q.st = S(0x3a4aa0, M_GLOW, .3f, .08f);
      q.cyl({0, 1.5f, .1f}, {0, 1.5f, .14f}, 2.3f, 2.3f, fine ? 24 : 10);
    }
    if (!fine) return;
    for (float s : {-1.f, 1.f}) solid(SOL_WEDGE, {c.x - 9, 0, c.z + s * 4.5f}, {4.5f, 0, 17}, s > 0 ? -PI / 2 : PI / 2, y + 9, y + 9, y + 18, SF_WOOD);
    m.st = S(0x4a2c1c, M_WOOD, .7f);
    m.box({c.x + 8.05f, y + 2.2f, c.z}, {.08f, 1.7f, 1.4f});
    for (int i = 0; i < 5; i++) {
      m.st = tr;
      m.bbox({c.x + 8, y, c.z - 4}, {c.x + 8 + .36f * (5 - i), y + .16f * (i + 1), c.z + 4}, 4);
    }
    solid(SOL_WEDGE, {c.x + 8.9f, 0, c.z}, {.9f, 0, 4}, PI, y, y, y + .8f, SF_CONCRETE, true);
    for (float s : {-4.f, 4.f}) {
      ledge({c.x + 8, y, c.z + s - .25f}, {c.x + 10.2f, y + .95f, c.z + s + .25f}, br, SF_CONCRETE, "Church Steps", tr, false);
    }
    poleSign({c.x + 15, y, c.z - 7}, PI / 2, 2.8f, 1.5f, tTown[16], .9f, true);
  }
  void townTower(vec3 c, bool fine) {  // municipal water tower with the town's name
    MB m = mb();
    m.st = S(0xa8bcc0, M_PLAIN, .55f);
    const float h = 27, R0 = 8.2f;
    int s = fine ? 28 : 12;
    lathe(m, {c.x, c.y + h, c.z}, {0, 1, 0},
          {{.8f, -5.5f}, {4, -4.6f}, {7, -2.2f}, {R0, 0}, {R0, 0}, {R0, 8}, {R0, 8}, {6.5f, 10.4f}, {3.4f, 12}, {.1f, 12.7f}}, s);
    m.cyl({c.x, c.y, c.z}, {c.x, c.y + h - 5, c.z}, .85f, .85f, fine ? 12 : 5, false);
    m.st = S(0x8fa4a8, M_METAL, .5f);
    for (int i = 0; i < 6; i++) {
      float a = TAU * i / 6;
      vec3 d{cosf(a), 0, sinf(a)};
      vec3 b = c + d * 9.6f, u = c + d * (R0 - .2f) + vec3{0, h, 0};
      m.cyl(b, u, .42f, .36f, fine ? 8 : 4, false);
      if (fine) solid(SOL_CYL, b, {.45f, 0, .45f}, 0, c.y, c.y + h, c.y + h, SF_METAL, true);
      float a2 = TAU * (i + 1) / 6;
      vec3 d2{cosf(a2), 0, sinf(a2)};
      for (float k : {.33f, .66f}) {
        vec3 p = lerp(b, u, k), q = lerp(c + d2 * 9.6f, c + d2 * (R0 - .2f) + vec3{0, h, 0}, k);
        m.cyl(p, q, .12f, .12f, 5, false);
        if (fine) {
          vec3 q0 = lerp(c + d2 * 9.6f, c + d2 * (R0 - .2f) + vec3{0, h, 0}, k - .33f);
          m.cyl(p, q0, .04f, .04f, 4, false);
        }
      }
    }
    m.cyl({c.x, c.y + h - .1f, c.z}, {c.x, c.y + h + .1f, c.z}, R0 + 1, R0 + 1, s);
    for (int f = 0; f < 2; f++) {
      const int N = fine ? 14 : 6;
      float a0 = f ? PI : 0;
      m.st = S(0xffffff, M_SIGN, .7f);
      for (int i = 0; i < N; i++) {
        float u0 = (float)i / N, u1 = (i + 1.f) / N, w = 2.5f, a = a0 + w * .5f - w * u0, b = a0 + w * .5f - w * u1;
        vec4 uv = tTown[17];
        float R1 = R0 + .05f;
        m.quadUV({c.x + cosf(a) * R1, c.y + h + 1.6f, c.z + sinf(a) * R1}, {c.x + cosf(b) * R1, c.y + h + 1.6f, c.z + sinf(b) * R1},
                 {c.x + cosf(b) * R1, c.y + h + 6.4f, c.z + sinf(b) * R1}, {c.x + cosf(a) * R1, c.y + h + 6.4f, c.z + sinf(a) * R1},
                 {lerp(uv.x, uv.z, u0), uv.y, lerp(uv.x, uv.z, u1), uv.w});
      }
    }
    m.st = S(0xff3020, M_GLOW, .5f, .8f);
    m.ball({c.x, c.y + h + 13.1f, c.z}, {.3f, .3f, .3f}, 8, 6);
    if (fine) {
      solid(SOL_CYL, c, {.85f, 0, .85f}, 0, c.y, c.y + h, c.y + h, SF_METAL);
      solid(SOL_CYL, c, {R0, 0, R0}, 0, c.y + h - 3.5f, c.y + h + 11.5f, c.y + h + 11.5f, SF_METAL);
    }
  }
  void clinicBuilding(const Rect &t, vec3 c, bool fine) {
    if (!t.has(c.x, c.z)) return;
    const float y = c.y;
    MB m = mb();
    // 2-story white/cream brick clinic facing West (-x) onto Palisade Ave
    blk({c.x - 10, y, c.z - 15}, {c.x + 10, y + 8.4f, c.z + 15}, S(0xdcd6c8, M_BRICK, .88f, 0, .5f), fine, SF_BRICK);
    m.st = S(0xece8dc, M_STONE, .75f, 0, 1);
    m.bbox({c.x - 10.3f, y + 8.0f, c.z - 15.3f}, {c.x + 10.3f, y + 8.9f, c.z + 15.3f});
    m.bbox({c.x - 10.15f, y + 4.3f, c.z - 15.1f}, {c.x - 9.95f, y + 4.65f, c.z + 15.1f});
    // red accent band + windows along west facade
    m.st = S(0xc62828, M_PAINT, .5f);
    m.bbox({c.x - 10.22f, y + 7.55f, c.z - 15.2f}, {c.x - 10.0f, y + 7.95f, c.z + 15.2f});
    panes({c.x - 10, y, c.z - 13}, {0, 0, 1}, {-1, 0, 0}, 26, 8, 1, 1.5f, 1.8f, 5.1f, 3, 710);
    // concrete ER apron out to Palisade Ave sidewalk
    m.st = S(0xb6b2a8, M_SIDEWALK, .92f);
    m.quad({c.x - 22, y + .06f, c.z + 18}, {c.x - 10, y + .06f, c.z + 18}, {c.x - 10, y + .06f, c.z - 18}, {c.x - 22, y + .06f, c.z - 18});
    // ER entrance canopy + double glass doors
    m.st = S(0xf0ece2, M_PAINT, .55f);
    m.bbox({c.x - 14.5f, y + 3.4f, c.z - 4.8f}, {c.x - 10.0f, y + 4.15f, c.z + 4.8f});
    m.st = S(0xc62828, M_PAINT, .45f);
    m.bbox({c.x - 14.58f, y + 3.55f, c.z - 4.86f}, {c.x - 10.0f, y + 3.92f, c.z + 4.86f});
    m.st = S(0x9ab8c4, M_PLAIN, .08f);
    m.bbox({c.x - 10.08f, y, c.z - 2.3f}, {c.x - 9.95f, y + 2.85f, c.z + 2.3f});
    m.st = S(0x3a3e44, M_METAL, .4f, 0, .5f);
    m.bbox({c.x - 10.12f, y, c.z - .05f}, {c.x - 9.98f, y + 2.88f, c.z + .05f});
    sign({c.x - 10.34f, y + 8.05f, c.z - 9.0f}, {0, 0, 18}, {0, 1.05f, 0}, tTown[31], .35f);
    sign({c.x - 14.62f, y + 3.38f, c.z - .9f}, {0, 0, 1.8f}, {0, 1.8f, 0}, tTown[33], .75f);
    if (fine) {
      m.st = S(0xd8dcd8, M_METAL, .4f, 0, .6f);
      for (float s : {-4.4f, 4.4f}) {
        m.cyl({c.x - 14.1f, y, c.z + s}, {c.x - 14.1f, y + 3.4f, c.z + s}, .11f, .11f, 8, false);
        solid(SOL_CYL, {c.x - 14.1f, y, c.z + s}, {.14f, 0, .14f}, 0, y, y + 3.4f, y + 3.4f, SF_METAL);
      }
    }
  }
  void policeStation(const Rect &t, vec3 c, bool fine) {
    if (!t.has(c.x, c.z)) return;
    const float y = c.y;
    MB m = mb();
    // 2-story brick & limestone police station facing West (-x) onto Bergenline Ave
    blk({c.x - 10, y, c.z - 14}, {c.x + 10, y + 8.4f, c.z + 14}, S(0x887664, M_BRICK, .88f, 0, .5f), fine, SF_BRICK);
    m.st = S(0xd4ccb8, M_STONE, .8f, 0, 1);
    m.bbox({c.x - 10.3f, y + 8.0f, c.z - 14.3f}, {c.x + 10.3f, y + 8.9f, c.z + 14.3f});
    m.bbox({c.x - 10.2f, y + 4.3f, c.z - 14.1f}, {c.x - 9.95f, y + 4.65f, c.z + 14.1f});
    m.st = S(0x1b3668, M_PAINT, .5f);
    m.bbox({c.x - 10.24f, y + 7.45f, c.z - 14.2f}, {c.x - 10.0f, y + 7.95f, c.z + 14.2f});
    panes({c.x - 10, y, c.z - 12}, {0, 0, 1}, {-1, 0, 0}, 24, 7, 1, 1.4f, 1.8f, 5.1f, 3, 730);
    // concrete cruiser apron out to Bergenline Ave sidewalk
    m.st = S(0xaeaaa0, M_SIDEWALK, .94f);
    m.quad({c.x - 22, y + .06f, c.z + 22}, {c.x - 10, y + .06f, c.z + 22}, {c.x - 10, y + .06f, c.z - 17}, {c.x - 22, y + .06f, c.z - 17});
    // stone portico + dark navy doors
    m.st = S(0xd4ccb8, M_STONE, .75f, 0, .9f);
    m.bbox({c.x - 13.4f, y + 3.3f, c.z - 3.8f}, {c.x - 10.0f, y + 4.05f, c.z + 3.8f});
    m.st = S(0x1b3668, M_PAINT, .45f);
    m.bbox({c.x - 10.10f, y, c.z - 1.9f}, {c.x - 9.95f, y + 2.8f, c.z + 1.9f});
    m.st = S(0x88a8c0, M_PLAIN, .1f);
    for (float s : {-.9f, .9f}) m.bbox({c.x - 10.13f, y + 1.25f, c.z + s - .55f}, {c.x - 10.08f, y + 2.45f, c.z + s + .55f});
    sign({c.x - 10.34f, y + 8.05f, c.z - 9.0f}, {0, 0, 18}, {0, 1.05f, 0}, tTown[32], .35f);
    if (fine) {
      // twin classic glowing blue-green precinct globe lamps
      for (float s : {-3.4f, 3.4f}) prop(PR_PRECINCT_LAMP, {c.x - 13.1f, y, c.z + s});
      // flagpole
      m.st = S(0xd8d8d2, M_METAL);
      m.cyl({c.x - 15.5f, y, c.z - 11}, {c.x - 15.5f, y + 10.5f, c.z - 11}, .08f, .05f, 8, false);
      decal(m, {c.x - 15.5f, y + 10.3f, c.z - 11.05f}, {0, -1.8f, 0}, {0, 0, -3.2f}, tStars);
    }
  }
  void fireHouse(const Rect &t, vec3 c, bool fine) {
    if (!t.has(c.x, c.z)) return;
    const float y = c.y;
    MB m = mb();
    blk({c.x - 14, y, c.z - 16}, {c.x + 14, y + 8, c.z}, S(0x94382c, M_BRICK, .9f, 0, .6f), fine, SF_BRICK);
    m.st = S(0xd8ccb0, M_STONE, .8f, 0, 1);
    m.bbox({c.x - 14.3f, y + 7.6f, c.z - 16.3f}, {c.x + 14.3f, y + 8.6f, c.z + .3f});
    m.bbox({c.x - 14.1f, y + 4.6f, c.z}, {c.x + 14.1f, y + 4.9f, c.z + .15f});
    docks({c.x - 13, y, c.z}, {1, 0, 0}, {0, 0, 1}, 18, 3, 4.6f, 4.2f);
    panes({c.x - 13, y, c.z}, {1, 0, 0}, {0, 0, 1}, 26, 9, 1, 1.3f, 1.8f, 5.4f, 3, 640);
    sign({c.x - 8, y + 7.65f, c.z + .32f}, {16, 0, 0}, {0, .9f, 0}, tTown[18]);
    m.st = S(0xb0a898, M_SIDEWALK, .95f);
    m.quad({c.x - 14, y + .07f, c.z + 14}, {c.x + 14, y + .07f, c.z + 14}, {c.x + 14, y + .07f, c.z}, {c.x - 14, y + .07f, c.z});
    if (fine) {
      m.st = S(0xd8d8d2, M_METAL);
      m.cyl({c.x + 12, y, c.z + 5}, {c.x + 12, y + 11, c.z + 5}, .08f, .05f, 8, false);
      decal(m, {c.x + 12.05f, y + 10.8f, c.z + 5}, {0, -1.9f, 0}, {3.4f, 0, 0}, tStars);
      prop(PR_HYDRANT, {c.x - 13, y, c.z + 13});
    }
  }
  // A concrete skate park behind the fire house: a spine and two quarter pipes, a pyramid with a ledge and rails, a wall to ride and a gap between two decks.
  void skatePark(const Rect &t, vec3 c, bool fine) {
    if (!t.has(c.x, c.z)) return;
    const float y = c.y + .02f;
    MB m = mb();
    const Finish con = S(0xb4b0a6, M_SIDEWALK, .7f), smoothC = S(0xc2beb2, M_STONE, .6f), iron = S(0xb8bcc0, M_METAL, .3f, 0, .9f);
    m.st = con;
    m.quad({c.x - 20, y, c.z + 15}, {c.x + 20, y, c.z + 15}, {c.x + 20, y, c.z - 15}, {c.x - 20, y, c.z - 15});
    if (!fine) {
      m.st = S(0xb08a5a, M_PLY, .5f);
      for (float s : {-1.f, 1.f}) m.bbox({c.x + s * 18.6f - 1.4f, y, c.z - 11}, {c.x + s * 18.6f + 1.4f, y + 1.9f, c.z + 6});
      return;
    }
    quarter(c.x + 16.6f, c.z - 2.5f, 0, 1.25f, 8.5f, 2.05f, 1.0f, "Firehouse Quarter", y);
    quarter(c.x - 16.6f, c.z - 2.5f, PI, 1.25f, 8.5f, 1.85f, 1.0f, "Tower Quarter", y);
    quarter(c.x - 1.3f, c.z - 9.5f, 0, 1.2f, 3.6f, 1.55f, .05f, "Palisade Spine", y);
    quarter(c.x + 1.3f, c.z - 9.5f, PI, 1.2f, 3.6f, 1.55f, .05f, "Palisade Spine", y);
    const float h = .95f, bx = 2.6f, cz = c.z + 1.6f;
    m.st = smoothC;
    for (int i = 0; i < 4; i++) {
      vec3 f = yawDir(i * PI / 2), r{-f.z, 0, f.x};
      vec3 o{c.x, y, cz};
      m.quad(o + f * (bx + 3) + r * -bx + vec3{0, .004f, 0}, o + f * bx + r * -bx + vec3{0, h, 0}, o + f * bx + r * bx + vec3{0, h, 0},
             o + f * (bx + 3) + r * bx + vec3{0, .004f, 0});
      m.quad(o + f * (bx + 3) + r * bx + vec3{0, .004f, 0}, o + f * bx + r * bx + vec3{0, h, 0}, o + r * (bx + 3) + f * bx + vec3{0, .004f, 0},
             o + r * (bx + 3) + f * bx + vec3{0, .004f, 0});
      solid(SOL_WEDGE, o + f * (bx + 1.5f), {1.5f, 0, bx}, i * PI / 2 + PI, y - .1f, y, y + h, SF_CONCRETE);
    }
    m.quad({c.x - bx, y + h, cz + bx}, {c.x + bx, y + h, cz + bx}, {c.x + bx, y + h, cz - bx}, {c.x - bx, y + h, cz - bx});
    solidBox({c.x - bx, y - .1f, cz - bx}, {c.x + bx, y + h, cz + bx}, SF_CONCRETE);
    ledge({c.x - bx, y + h, cz - bx + .15f}, {c.x + bx, y + h + .38f, cz - bx + .7f}, S(0x8a3a2c, M_BRICK, .8f, 0, .3f), SF_CONCRETE, "Pyramid Ledge", iron);
    std::vector<vec3> k{{c.x - bx - 2.6f, y + .62f, cz + 1.7f},
                        {c.x - bx + .2f, y + h + .45f, cz + 1.7f},
                        {c.x + bx - .2f, y + h + .45f, cz + 1.7f},
                        {c.x + bx + 2.6f, y + .62f, cz + 1.7f}};
    for (int i = 0; i < 3; i++) {
      pipeRail(k[i], k[i + 1], .036f, S(0xf2c21a, M_METAL, .35f), nullptr, 1.8f);
      rails.pop_back();
    }
    rail(k, SF_METAL, "Double Kink");
    for (float s : {-1.f, 1.f}) {
      float x = c.x + s * 9;
      slab({x - 2.2f, y, c.z + 9.5f}, {x + 2.2f, y + .3f, c.z + 12.5f}, smoothC, SF_CONCRETE);
      m.st = iron;
      for (float z : {c.z + 9.5f, c.z + 12.5f}) {
        m.bbox({x - 2.2f, y + .25f, z - .02f}, {x + 2.2f, y + .305f, z + .02f});
        rail({{x - 2.2f, y + .305f, z}, {x + 2.2f, y + .305f, z}}, SF_METAL, "Two Decks");
      }
    }
    kicker(c.x + 9.8f, c.z - 12.6f, PI, 1.2f, 1.2f, .6f, y);
    pipeRail({c.x + 6, y + .4f, c.z - 6}, {c.x + 12.5f, y + .4f, c.z - 6}, .034f, S(0xd8301f, M_METAL, .35f), "Firehouse Flat Bar", 3, true);
    m.st = S(0x9a968c, M_STONE, .8f, 0, 1);
    m.quad({c.x - 14, y, c.z - 13.6f}, {c.x - 5, y, c.z - 13.6f}, {c.x - 5, y + 2.4f, c.z - 14.7f}, {c.x - 14, y + 2.4f, c.z - 14.7f});
    m.bbox({c.x - 14, y, c.z - 15}, {c.x - 5, y + 2.4f, c.z - 14.7f});
    solid(SOL_WEDGE, {c.x - 9.5f, 0, c.z - 14.15f}, {.55f, 0, 4.5f}, -PI / 2, y - .1f, y, y + 2.4f, SF_CONCRETE);
    rail({{c.x - 14, y + 2.42f, c.z - 14.75f}, {c.x - 5, y + 2.42f, c.z - 14.75f}}, SF_CONCRETE, "Wallride Lip");
    const vec3 up = norm(vec3{0, 2.4f, -1.1f});
    for (int i = 0; i < 2; i++) decal(m, vec3{c.x - 13.2f + i * 4.2f, y + .25f, c.z - 13.68f}, {3.6f, 0, 0}, up * 1.5f, tTags[i * 3 + 2]);
    groundArt({c.x + 8, 0, c.z + 3}, {3.2f, 0, 0}, {0, 0, -3.2f}, tTags[4], y + .012f);
    fence({c.x - 20, y, c.z - 15.2f}, {c.x + 20, y, c.z - 15.2f}, 3);
    fence({c.x + 20, y, c.z - 15}, {c.x + 20, y, c.z + 15}, 3);
    prop(PR_COUCH, {c.x - 12, y, c.z + 13.6f}, PI);
    prop(PR_PICNIC, {c.x + 1, y, c.z + 13.4f}, 0);
    for (float s : {-1.f, 1.f}) prop(PR_LAMP, {c.x + s * 18, y - CURB, c.z + 14.6f}, -PI / 2);
    prop(PR_TRASH, {c.x - 4, y, c.z + 14}, 0);
  }
  // Ball field with a backstop, a court with hoops, and a concrete drainage bowl skaters have claimed.
  void ballPark(const Rect &t, Rect b, bool fine) {
    const float y = NJ_Y + CURB;
    grass(std::max(b.x0 + 3.4f, t.x0), std::min(b.x1 - 3.4f, t.x1), std::max(b.z0 + 3.4f, t.z0), std::min(b.z1 - 3.4f, t.z1), y + .03f, 0x5f8a34);
    MB m = mb();
    vec3 h{b.x0 + 14, y, b.z0 + 14};
    if (t.has(h.x + 20, h.z + 20)) {
      m.st = S(0xa8784a, M_ROOF, .95f);
      const int N = fine ? 20 : 8;
      for (int i = 0; i < N; i++) {
        float a = PI / 2 * i / N, c = PI / 2 * (i + 1) / N;
        m.quad(h + vec3{0, .05f, 0}, h + vec3{cosf(c) * 34, .05f, sinf(c) * 34}, h + vec3{cosf(a) * 34, .05f, sinf(a) * 34}, h + vec3{0, .05f, 0});
      }
      m.st = S(0x5f8a34, M_GRASS, .95f);
      m.quad(h + vec3{3, .06f, 3}, h + vec3{3, .06f, 25}, h + vec3{25, .06f, 25}, h + vec3{25, .06f, 3});
      if (fine) {
        m.st = S(0xf0ece2, M_PAINT, .8f);
        for (vec2 q : {vec2{0, 0}, vec2{27, 0}, vec2{27, 27}, vec2{0, 27}}) m.box(h + vec3{q.x, .07f, q.y}, {.25f, .03f, .25f});
        line(h.x, h.z, h.x + 60, h.z, .1f, 0xf0ece2, y + .07f);
        line(h.x, h.z, h.x, h.z + 60, .1f, 0xf0ece2, y + .07f);
        fence(h + vec3{-6, 0, 5}, h + vec3{-6, 0, -6}, 5);
        fence(h + vec3{-6, 0, -6}, h + vec3{5, 0, -6}, 5);
        for (int i = 0; i < 2; i++) {
          vec3 q = h + (i ? vec3{-4, 0, 16} : vec3{16, 0, -4});
          prop(PR_BENCH, q, i ? PI / 2 : 0);
        }
      }
    }
    vec3 c{b.x1 - 26, y, b.z1 - 22};
    if (t.has(c.x, c.z)) {
      m.st = S(0x416859, M_ASPHALT, .9f);
      m.quad({c.x - 16, y + .045f, c.z + 9.5f}, {c.x + 16, y + .045f, c.z + 9.5f}, {c.x + 16, y + .045f, c.z - 9.5f},
             {c.x - 16, y + .045f, c.z - 9.5f});
      basketballCourt(c.x, c.z, y + .045f, false, fine);
    }
    // a street course beside the court: banks, a ledge, a flat bar and quarter pipes
    vec3 k{b.x0 + 44, y, b.z1 - 24};
    if (!t.has(k.x, k.z)) return;
    m.st = S(0xb0aa9e, M_SIDEWALK, .85f);
    m.quad({k.x - 34, y + .045f, k.z + 12}, {k.x + 34, y + .045f, k.z + 12}, {k.x + 34, y + .045f, k.z - 12}, {k.x - 34, y + .045f, k.z - 12});
    if (!fine) return;
    quarter(k.x - 29, k.z, PI, 2.1f, 9, 2.1f, 1.2f, "Heights Quarter", y + .045f);
    quarter(k.x + 29, k.z, 0, 2.1f, 9, 2.1f, 1.2f, "Heights Quarter", y + .045f);
    ledge({k.x - 12, y, k.z - 6}, {k.x - 4, y + .5f, k.z - 5}, S(0xa8a296, M_STONE, .8f, 0, .3f), SF_CONCRETE, "Heights Ledge",
          S(0x8c9296, M_METAL, .3f, 0, .9f));
    pipeRail({k.x + 4, y + .55f, k.z + 5}, {k.x + 12, y + .55f, k.z + 5}, .035f, S(0xd8481f, M_METAL, .3f, 0, .7f), "Heights Rail", 2.4f);
    kicker(k.x - 2.6f, k.z + 1, 0, 1.6f, 2.4f, .75f, y + .045f);
    m.st = S(0xb0aa9e, M_STONE, .8f);
    m.bbox({k.x - 1, y, k.z - 1.4f}, {k.x + 3, y + .795f, k.z + 3.4f}, 4);
    solidBox({k.x - 1, y, k.z - 1.4f}, {k.x + 3, y + .795f, k.z + 3.4f}, SF_CONCRETE);
    kicker(k.x + 4.6f, k.z + 1, PI, 1.6f, 2.4f, .75f, y + .045f);
  }
  void bodyShop(const Rect &t, Rect b, bool fine) {  // repair garages, a used car lot under bunting, junked cars behind
    const float y = NJ_Y + CURB;
    MB m = mb();
    if (t.has(b.x0 + 40, b.z0 + 24)) {
      blk({b.x0 + 8, y, b.z0 + 10}, {b.x0 + 62, y + 6.4f, b.z0 + 32}, S(0xb8a888, M_STONE, .95f, 0, .5f), fine);
      m.st = S(0x2a4a86, M_PLAIN, .6f);
      m.bbox({b.x0 + 7.9f, y + 5, b.z0 + 9.9f}, {b.x0 + 62.1f, y + 6.6f, b.z0 + 32.1f}, 4);
      docks({b.x0 + 9, y, b.z0 + 32}, {1, 0, 0}, {0, 0, 1}, 52, 7, 5, 4.2f, fine ? 3 : -1);
      sign({b.x0 + 16, y + 5.1f, b.z0 + 32.14f}, {34, 0, 0}, {0, 1.4f, 0}, tTown[19], .2f);
    }
    carPark(t, {b.x0 + 4, b.x0 + 80, b.z0 + 34, b.z1 - 4}, y, .3f, 19, fine, {b.z0 + 46, b.z0 + 60});
    carPark(t, {b.x1 - 78, b.x1 - 4, b.z0 + 4, b.z1 - 4}, y, .92f, 20, fine, {b.z0 + 60, b.z0 + 74, b.z0 + 88, b.z0 + 102});
    vec3 o{b.x1 - 40, y, b.z0 + 24};
    if (t.has(o.x, o.z)) {
      blk({o.x - 12, y, o.z - 8}, {o.x + 12, y + 3.8f, o.z + 4}, S(0xf0ece2, M_PLAIN, .6f), fine);
      m.st = S(0xd8301f, M_PLAIN, .5f);
      m.bbox({o.x - 12.5f, y + 3.4f, o.z - 8.5f}, {o.x + 12.5f, y + 4.0f, o.z + 5.5f});
      panes({o.x - 12, y, o.z + 4}, {1, 0, 0}, {0, 0, 1}, 24, 6, 1, 3.4f, 2.2f, .5f, 3, 680);
      board({o.x - 9, y + 4, o.z + 5.4f}, {18, 0, 0}, {0, 2.6f, 0}, tTown[20], .4f);
      if (fine)
        for (int i = 0; i < 4; i++) {
          pennants({b.x1 - 74, y + 5.5f, b.z0 + 53 + i * 14.f}, {b.x1 - 8, y + 5.5f, b.z0 + 53 + i * 14.f}, 1.4f, 60 + i);
          m.st = S(0xd8d8d2, M_METAL);
          for (float x : {b.x1 - 74, b.x1 - 8}) m.cyl({x, y, b.z0 + 53 + i * 14.f}, {x, y + 5.6f, b.z0 + 53 + i * 14.f}, .06f, .05f, 6, false);
        }
    }
  }
  // A flyover the highway department never finished: up, a broken edge, a gap, and a stump to land on.
  void overpass(const Rect &t, bool fine) {
    const float X = -1806, Y = NJ_Y, HW = 5;
    Way w({{X, Y + CURB, -508}, {X, Y + 3, -540}, {X, Y + 9, -588}, {X, Y + 11.2f, -606}, {X, Y + 13, -622}}),
        w2({{X, Y + 9.6f, -652}, {X, Y + 9, -664}, {X, Y + 4, -700}, {X, Y + CURB, -730}});
    const Finish c = S(0xb4ac9c, M_STONE, .9f, 0, 1), cp = S(0xc4bdae, M_STONE, .85f, 0, 1);
    int part = 0;
    for (const Way *q : {&w, &w2}) {
      part++;
      for (size_t i = 0; i + 1 < q->p.size(); i++) {
        vec3 a = q->p[i], b = q->p[i + 1], m_ = (a + b) * .5f;
        if (!t.has(m_.x, m_.z)) continue;
        MB m = mb();
        ribbon(*q, i, i + 1, -HW, HW, .01f, S(0x9a968c, M_SIDEWALK, .95f));
        m.st = c;
        bool fill = std::max(a.y, b.y) < Y + 9.2f;
        float d0 = fill ? a.y - Y : 1.1f, d1 = fill ? b.y - Y : 1.1f;
        for (float s : {-1.f, 1.f}) {
          vec3 u = a + vec3{s * HW, 0, 0}, v = b + vec3{s * HW, 0, 0};
          m.quadFacing(u - vec3{0, d0, 0}, v - vec3{0, d1, 0}, v, u, {s, 0, 0});
          wall(*q, i, i + 1, s * (HW - .15f), .3f, 0, .8f, c, cp);
          if (fine) {
            vec3 e{s * (HW - .15f), 0, 0};
            slope(a + e, b + e, .15f, 0, .8f, SF_CONCRETE, true);
            rail({a + e + vec3{0, .82f, 0}, b + e + vec3{0, .82f, 0}}, SF_CONCRETE, "Dead End Flyover");
          }
        }
        m.quadFacing(a - vec3{HW, d0, 0}, a - vec3{-HW, d0, 0}, b - vec3{-HW, d1, 0}, b - vec3{HW, d1, 0}, {0, -1, 0});
        for (int e = 0; e < 2; e++) {
          vec3 z = e ? b : a;
          float d = e ? d1 : d0;
          m.quadFacing(z - vec3{HW, d, 0}, z - vec3{-HW, d, 0}, z + vec3{HW, 0, 0}, z - vec3{HW, 0, 0}, e ? b - a : a - b);
        }
        if (fine) slope(a, b, HW, fill ? std::min(a.y, b.y) - Y + .5f : 1.1f, 0, SF_CONCRETE);
      }
      vec3 e = part == 1 ? q->p.back() : q->p[0];
      float s = part == 1 ? -1.f : 1.f;
      if (t.has(e.x, e.z)) {
        MB m = mb();
        for (float x : {-3.2f, 3.2f}) {
          blk({e.x + x - .7f, Y, e.z - s * 4.7f - .7f}, {e.x + x + .7f, e.y - 1.1f, e.z - s * 4.7f + .7f}, c, fine);
        }
        m.st = c;
        m.bbox({e.x - HW, e.y - 1.9f, e.z - s * 4.7f - .9f}, {e.x + HW, e.y - 1.1f, e.z - s * 4.7f + .9f});
        if (fine) {
          Rng r(12);
          m.st = S(0x6a3a24, M_METAL, .8f);
          for (int i = 0; i < 16; i++) {
            vec3 p{e.x + r.r(-HW + .3f, HW - .3f), e.y - r.r(.15f, .9f), e.z};
            m.cyl(p, p + vec3{r.r(-.2f, .2f), r.r(-.5f, .2f), s * r.r(.5f, 1.6f)}, .022f, .018f, 5, false);
          }
          if (part == 1)
            for (float x : {-3.f, 0.f, 3.f}) prop(PR_SAWHORSE, {e.x + x, Y + 3.1f, -541}, PI / 2);
        }
      }
    }
  }
  // The mud round the flyover: spoil heaps, pipes, a cabin and a digger nobody has started since the money ran out.
  void site(const Rect &t, bool fine) {
    const float y = NJ_Y + CURB;
    float a = std::max(t.x0, -1830.f), b = std::min(t.x1, -1784.f);
    MB m = mb();
    for (vec2 z : {vec2{-744, -607}, vec2{-593, -490}}) {
      float c = std::max(t.z0, z.x), d = std::min(t.z1, z.y);
      if (b > a && d > c) {
        m.st = S(0x8a6c48, M_ROOF, .95f);
        m.quad({a, y + .07f, d}, {b, y + .07f, d}, {b, y + .07f, c}, {a, y + .07f, c});
      }
    }
    Rng r(66);
    for (int i = 0; i < 7; i++) {
      vec3 p{i & 1 ? r.r(-1828, -1818) : r.r(-1795, -1788), y, -725 + i * 34.f};
      float h = r.r(1.4f, 3), w = h * 1.7f;
      if (fabsf(p.z + 600) < 10 || !t.has(p.x, p.z)) continue;
      m.st = S(rgb(0x94744c) * r.r(.8f, 1.1f), M_ROOF, .95f);
      lathe(m, p, {0, 1, 0}, {{w, 0}, {w * .72f, h * .45f}, {w * .3f, h * .9f}, {.05f, h}}, fine ? 14 : 6);
      if (fine)
        for (float s : {0.f, PI}) solid(SOL_WEDGE, p - yawDir(s) * (w * .42f), {w * .42f, 0, w * .5f}, s, y, y, y + h * .85f, SF_DIRT);
    }
    if (!fine) return;
    if (t.has(-1796, -668)) {
      m.st = S(0x9a968c, M_STONE, .9f);
      for (int i = 0; i < 6; i++) {
        float z = -668 + (i % 3) * 1.75f + (i / 3) * .87f, h = .85f + (i / 3) * 1.5f;
        lathe(m, {-1799, y + h, z}, {1, 0, 0}, {{.62f, 0}, {.85f, 0}, {.85f, 0}, {.85f, 5}, {.85f, 5}, {.62f, 5}, {.62f, 5}, {.62f, 0}}, 16);
      }
      solidBox({-1799, y, -668.9f}, {-1794, y + 1.7f, -663.6f}, SF_CONCRETE);
      digger({-1822, y, -655}, 1.1f);
    }
    if (t.has(-1822, -520)) {
      blk({-1828, y, -526}, {-1822, y + 2.7f, -514}, S(0x3a6a9a, M_CORRUGATE, .7f), true, SF_METAL);
      panes({-1822, y, -514}, {0, 0, -1}, {1, 0, 0}, 12, 3, 1, 1.4f, 1, 1.1f, 3, 90);
    }
    for (float z = -738; z < -495; z += 16)
      if (t.has(-1783, z) && fabsf(z + 600) > 12) fence({-1783, y, z}, {-1783, y, z + 14.5f}, 2);
  }
  // Terrace on the cliff edge with the whole of Midtown in front of it.
  void lookout(const Rect &t, bool fine) {
    const vec3 c{-1392, NJ_Y + CURB, -560};
    if (!t.has(c.x, c.z)) return;
    MB m = mb();
    m.st = S(0xb8a890, M_PAVER, .9f);
    m.quad({c.x - 19, c.y + .045f, c.z + 26}, {c.x + 5.9f, c.y + .045f, c.z + 26}, {c.x + 5.9f, c.y + .045f, c.z - 26}, {c.x - 19, c.y + .045f, c.z - 26});
    const Finish st = S(0x9a8e7a, M_STONE, .9f, 0, .7f), cp = S(0xc4b8a0, M_STONE, .8f, 0, 1);
    m.st = st;
    m.cyl({c.x - 9, c.y, c.z}, {c.x - 9, c.y + .55f, c.z}, 3.2f, 3.2f, fine ? 28 : 10);
    m.st = cp;
    m.bbox({c.x - 10.4f, c.y + .55f, c.z - 1.4f}, {c.x - 7.6f, c.y + 1.5f, c.z + 1.4f}, 4);
    lathe(m, {c.x - 9, c.y + 1.5f, c.z}, {0, 1, 0}, {{1.3f, 0}, {.9f, 9.5f}, {.9f, 9.5f}, {.03f, 11}}, 4);
    m.st = S(0x6a5a34, M_METAL, .4f, 0, .7f);
    m.bbox({c.x - 7.6f, c.y + .7f, c.z - .9f}, {c.x - 7.54f, c.y + 1.35f, c.z + .9f});
    m.st = S(0xd8d8d2, M_METAL, .5f);
    for (float s : {-1.f, 1.f}) {
      vec3 q{c.x - 4, c.y, c.z + s * 14};
      m.cyl(q, q + vec3{0, 13, 0}, .1f, .06f, 8, false);
      decal(m, q + vec3{0, 12.8f, .05f}, {0, -2.4f, 0}, {4.4f, 0, 0}, tStars);
    }
    if (!fine) return;
    solid(SOL_CYL, {c.x - 9, 0, c.z}, {3.2f, 0, 3.2f}, 0, c.y - .2f, c.y + .55f, c.y + .55f, SF_CONCRETE);
    solid(SOL_CYL, {c.x - 9, 0, c.z}, {.9f, 0, .9f}, 0, c.y, c.y + 4.6f, c.y + 4.6f, SF_CONCRETE);
    {
      std::vector<vec3> rg;
      for (int i = 0; i < 28; i++) {
        float a = TAU * i / 28;
        rg.push_back({c.x - 9 + cosf(a) * 3.2f, c.y + .57f, c.z + sinf(a) * 3.2f});
      }
      rail(rg, SF_CONCRETE, "Monument Ring", true);
    }
    for (int i = 0; i < 6; i++) {
      float z = c.z - 20 + i * 8;
      vec3 p{c.x + 3.4f, c.y, z};
      if (i == 4) {
        prop(PR_BENCH, {c.x - 1.6f, c.y, z + 4}, PI / 2);
        continue;
      }
      prop(PR_BINOCULARS, p, 0);
      prop(PR_BENCH, {c.x - 1.6f, c.y, z + 4}, PI / 2);
    }
    Rng fr(5);
    for (float s : {-1.f, 1.f}) {
      ledge({c.x - 16, c.y, c.z + s * 22 - .6f}, {c.x - 4, c.y + .6f, c.z + s * 22 + .6f}, st, SF_CONCRETE, "Lookout Planter", cp, false);
      foliage(m, {c.x - 10, c.y + .85f, c.z + s * 22}, {5.6f, .3f, .45f}, 90, fr, .22f, .2f);
    }
    prop(PR_HOTDOG, {c.x - 15, c.y, c.z + 13}, PI);
    poleSign({c.x - 17.5f, c.y, c.z - 13}, PI, 3.6f, 1.8f, tTown[21], 1.2f, true);
  }
  void greenGantry(const Rect &t, bool fine) {
    const float X = -1772, Y = NJ_Y;
    if (!t.has(X, BR_Z)) return;
    if (fine)
      gantry(X, Y, BR_Z - 9.5f, BR_Z + 9.5f, {{{BR_Z - 4.4f, 7.6f}, tGreen[9]}}, {{{BR_Z + 4.4f, 7.6f}, tGreen[0]}});
    else {
      MB m = mb();
      m.st = S(0x8f999c, M_METAL, .5f, 0, .4f);
      m.bbox({X - .5f, Y + 6, BR_Z - 9.5f}, {X + .5f, Y + 7.5f, BR_Z + 9.5f});
      for (float z : {-9.5f, 9.5f}) m.bbox({X - .4f, Y, BR_Z + z - .15f}, {X + .4f, Y + 7, BR_Z + z + .15f});
      m.st = S(0x0c5a3a, M_PLAIN, .6f);
      m.bbox({X + .6f, Y + 5.4f, BR_Z - 8.2f}, {X + .7f, Y + 8.1f, BR_Z - .6f});
    }
  }

#include "world/ext/casino_blocks.inl"

  // ---- everything on one tile of the Jersey side ----
  void jersey(const Rect &t, bool fine) {
    const float Y = NJ_Y, HW = NJ_HW, xe = NjLand::CX0, ZN = NJ_ST[0] - HW, ZS = NJ_ST[9] + HW;
    if (t.x1 <= NJ_OLD_EDGE) {
      // Western NJ Plateau: Palisade Airfield + Palisade Airpark Industrial District + Northern Reservoir Turnaround.
      noiseWall(t, fine);
      std::vector<Rect> ground{t};
      if (t.z0 < CasinoCity::airportZ + HW) casinoStreets(t, fine, ground);
      if (t.z1 <= -1500) {
        for (Rect r : ground) grass(r.x0, r.x1, r.z0, r.z1, Y);
        return;
      }
      const vec3 field = AIRFIELD[1];
      cutGround(ground, {field.x - 42, field.x + 42, field.z - 180, field.z + 180});
      cutGround(ground, {field.x - 96, field.x - 42, field.z - 165, field.z + 165});
      cutGround(ground, {field.x + 42, AIRPORT_RD - HW, field.z - 6, field.z + 6});
      cutGround(ground, {AIRPORT_RD - 22, AIRPORT_RD + 22, -1312, -1264});
      const Finish asph = S(0x4a4b4f, M_ASPHALT, .94f), conc = S(0x88847a, M_SIDEWALK, .92f);
      // Each junction belongs to one road only.
      for (auto span : {std::pair<float, float>{MAP_X0 - 6, IND_WEST_X - HW},
                        {IND_WEST_X + HW, AIRPORT_RD - HW}, {AIRPORT_RD + HW, NJ_OLD_EDGE}})
        street_(t, {span.first, Y, BR_Z}, {span.second, Y, BR_Z}, 8, {AIRPORT_RD, IND_WEST_X}, fine, &ground);
      street_(t, {AIRPORT_RD, Y, -1264}, {AIRPORT_RD, Y, IND_ST_S + HW}, HW,
              {BR_Z, AIRFIELD[1].z, IND_ST_M, NJ_ST[8], NJ_ST[9], IND_ST_S}, fine, &ground);
      street_(t, {IND_WEST_X, Y, BR_Z - 8}, {IND_WEST_X, Y, IND_ST_S + HW}, HW, {BR_Z, IND_ST_M, NJ_ST[9], IND_ST_S}, fine, &ground);
      for (float z : {IND_ST_M, NJ_ST[9], IND_ST_S})
        street_(t, {IND_WEST_X + HW, Y, z}, {AIRPORT_RD - HW, Y, z}, HW, {IND_WEST_X, AIRPORT_RD}, fine, &ground);
      for (float z : {NJ_ST[8], NJ_ST[9], IND_ST_S})
        street_(t, {AIRPORT_RD + HW, Y, z}, {NJ_OLD_EDGE, Y, z}, HW, {AIRPORT_RD}, fine, &ground);
      // Wooded buffers along the outer perimeter & northern hills (strictly clear of industrial lots & roads)
      woods(t, MAP_X0 + 12, CasinoCity::X[1] - 16, -1390, BR_Z - 48, Y, 25, fine);
      woods(t, CasinoCity::X[1] + 16, AIRPORT_RD - 30, -1390, CasinoCity::airportZ - 15, Y, 20, fine);
      woods(t, CasinoCity::X[1] - 16, AIRPORT_RD - 30, CasinoCity::airportZ + 15, BR_Z - 48, Y, 25, fine);
      woods(t, AIRPORT_RD + 30, NJ_OLD_EDGE - 10, -1390, -1120, Y, 25, fine);
      woods(t, MAP_X0 + 12, IND_WEST_X - 24, BR_Z + 45, 1080, Y, 20, fine);
      woods(t, IND_WEST_X - 10, NJ_OLD_EDGE - 10, IND_ST_S + 28, 1080, Y, 24, fine);

      // Paved industrial lots (clipped cleanly per tile via slabIn)
      auto indLot = [&](float x0, float x1, float z0, float z1) {
        if (!t.meets(x0, x1, z0, z1)) return;
        cutGround(ground, {x0, x1, z0, z1});
        Rect bed{x0 + 3.2f, x1 - 3.2f, z0 + 3.2f, z1 - 3.2f};
        slabIn(t, x0, x1, z0, z1, Y, conc, fine, &bed, asph, true);
      };
      // Zone A3: North Turnpike Logistics (east of Airport Rd, north of BR_Z)
      indLot(AIRPORT_RD + HW + 2, NJ_OLD_EDGE - 6, -1085, BR_Z - 14);
      // Zone A1: Airpark East Freight Strip (east of Airport Rd, south of BR_Z to Foundry Blvd)
      indLot(AIRPORT_RD + HW + 2, NJ_OLD_EDGE - 6, BR_Z + 14, -468);
      indLot(AIRPORT_RD + HW + 2, NJ_OLD_EDGE - 6, -450, -148);
      indLot(AIRPORT_RD + HW + 2, NJ_OLD_EDGE - 6, -128, NJ_ST[8] - HW - 2);
      indLot(AIRPORT_RD + HW + 2, NJ_OLD_EDGE - 6, NJ_ST[8] + HW + 2, NJ_ST[9] - HW - 2);
      indLot(AIRPORT_RD + HW + 2, NJ_OLD_EDGE - 6, NJ_ST[9] + HW + 2, IND_ST_S - HW - 2);
      // Zone A2: South Airpark Intermodal & Salvage District (west of Airport Rd, south of Freight Ave)
      indLot(IND_WEST_X + HW + 2, AIRPORT_RD - HW - 2, IND_ST_M + HW + 2, NJ_ST[9] - HW - 2);
      indLot(IND_WEST_X + HW + 2, AIRPORT_RD - HW - 2, NJ_ST[9] + HW + 2, IND_ST_S - HW - 2);

      const float y = Y + CURB;
      for (Rect r : ground) grass(r.x0, r.x1, r.z0, r.z1, Y);
      // Zone A3 buildings
      if (t.has(-2050, -860)) indDriveThruWarehouse({-2050, y, -860}, 62, 34, 9.5f, false, 0x6c7478, fine, &tIndAirCargo);
      if (t.has(-2050, -1000)) indTankFarm({-2050, y, -1000}, 2, 2, 7.5f, 10.f, false, 0xdcdad2, 0xb83624, fine, &tIndRefinery);

      // Zone A1 Block 1: Highway Logistics Hub & Weigh Gate
      if (t.has(-2108, -600)) indWeighGate({-2108, y, -600}, 0, fine, &tIndPortGate);
      if (t.has(-2034, -600)) indDriveThruWarehouse({-2034, y, -600}, 54, 36, 9.5f, true, 0x767c7e, fine, &tIndAirCargo);
      if (t.has(-2118, -502)) indHighMastLight({-2118, y, -502}, 15.f, fine);

      // Zone A1 Block 2: Palisade Air Cargo Center + "Foundry Banks" DIY Industrial Skatepark (across from Palisade Airfield)
      if (t.has(-2094, -422)) {
        // Foundry Banks DIY Skatepark (x = -2116..-2072, z = -444..-402)
        MB sm = mb();
        sm.st = S(0xb2aa9c, M_SIDEWALK, .9f);
        sm.quad({-2116, y + .025f, -402}, {-2072, y + .025f, -402}, {-2072, y + .025f, -444}, {-2116, y + .025f, -444});
        extGrindLedge({-2104, y, -438}, {-2084, y + .56f, -436}, 0x847e76, 0xd8a224, "Foundry Hubba", fine);
        extGrindLedge({-2104, y, -408}, {-2084, y + .44f, -406}, 0x847e76, 0x7a3a2c, "Airpark Curb", fine);
        if (fine) {
          quarter(-2110.f, -422.f, 0.f, 1.55f, 11.f, 2.2f, 1.4f, "Foundry Quarter W", y);
          quarter(-2078.f, -422.f, PI, 1.55f, 11.f, 2.2f, 1.4f, "Foundry Quarter E", y);
          kicker(-2096.f, -422.f, 0.f, 2.1f, 3.2f, .95f, y);
          kicker(-2092.f, -422.f, PI, 2.1f, 3.2f, .95f, y);
          pipeRail({-2104, y + .48f, -429}, {-2084, y + .48f, -429}, .044f, S(0xe4aa22, M_METAL, .4f), "Airpark Flatbar", 3.5f, true);
          pipeRail({-2102, y + .52f, -414}, {-2086, y + .52f, -414}, .044f, S(0x2c4862, M_METAL, .4f), "Cargo Rail", 3.5f, true);
          extWarmLight({-2094, y + 6.5f, -422}, 18.f);
        }
      }
      if (t.has(-2046, -370)) indDriveThruWarehouse({-2046, y, -370}, 68, 30, 9.5f, true, 0x5c6a74, fine, &tIndAirCargo);
      if (t.has(-2046, -230)) indDriveThruWarehouse({-2046, y, -230}, 68, 30, 9.5f, true, 0x6e7470, fine, &tIndAirCargo);
      if (t.has(-2118, -300)) indHighMastLight({-2118, y, -300}, 15.f, fine);

      // Zone A1 Block 3: Bergen Iron & Foundry Complex + Freight Rail Spur + Substation + Steel Stockyard
      if (t.has(-2054, -56)) indSawtoothFactory({-2054, y, -56}, 64, 34, 9.2f, 5, 0x8a3d2e, true, fine, &tIndFoundry);
      if (t.has(-2054, 62)) indSawtoothFactory({-2054, y, 62}, 64, 32, 8.8f, 5, 0x7e4232, true, fine);
      if (t.has(-1992, 16)) indRailSpur({-1992, y, -112}, {-1992, y, 164}, fine, 3, 41);
      if (t.has(-2092, 145)) indSubstation({-2092, y, 145}, 28, 22, fine);
      if (t.has(-2054, 6)) {
        // Steel I-beam & container stockyard between the two foundry halls + Airport Rd fence
        MB cm = mb();
        for (int i = 0; i < 3; i++) {
          float cx = -2078.f + i * 16.f;
          container(cm, {cx, y, 2.f}, true, (i & 1) ? 0x6a5a4a : 0x3c5262, -1);
          if (fine) solidBox({cx, y, 2.f}, {cx + 12.2f, y + 2.61f, 4.44f}, SF_METAL);
        }
        if (fine) {
          fence({-2126, y, -124}, {-2126, y, -34}, 2.4f);
          fence({-2126, y, 36}, {-2126, y, 176}, 2.4f);
        }
      }

      // Zone A1 Block 4: Intermodal Container Transfer Yard (Pershing Rd to Edgewater St)
      if (t.has(-2048, 300)) {
        indYardCrane({-2048, y, 300}, 20.f, 13.f, true, 0xc8641e, fine);
        MB cm = mb();
        static const unsigned ic[] = {0x8a2c22, 0x1f4a7a, 0x2a6a4a, 0xc8761c, 0x6a6e72};
        for (int i = 0; i < 4; i++) {
          float cx = -2094.f + i * 14.f;
          for (float cz : {292.f, 306.f}) {
            container(cm, {cx, y, cz}, true, ic[(i + (cz > 300 ? 2 : 0)) % 5], i * 2);
            if (fine) solidBox({cx, y, cz}, {cx + 12.2f, y + 2.61f, cz + 2.44f}, SF_METAL);
          }
        }
        indHighMastLight({-2114, y, 244}, 15.f, fine);
      }

      // Zone A1 Block 5: Palisade Concrete & Precast Works (Edgewater St to Foundry Blvd)
      if (t.has(-2052, 515)) indSawtoothFactory({-2052, y, 515}, 62, 36, 8.8f, 4, 0x9c7e5c, true, fine);
      if (t.has(-2042, 668)) indAggregateHopper({-2042, y, 668}, 0.f, fine);
      if (t.has(-2114, 725)) indHighMastLight({-2114, y, 725}, 15.f, fine);

      // Zone A2 North (z = 48..392): Low-profile Intermodal Rail & Container Yard under Runway 36 approach (strictly <= 8m!)
      if (t.has(-2350, 145)) indRailSpur({-2428, y, 145}, {-2270, y, 145}, fine, 2, 71);
      if (t.has(-2350, 222)) indRailSpur({-2428, y, 222}, {-2270, y, 222}, fine, 2, 73);
      if (t.has(-2350, 315)) {
        MB cm = mb();
        static const unsigned ic[] = {0x1f4a7a, 0x8a2c22, 0x2a6a4a, 0xc8761c, 0x5c646a};
        for (int i = 0; i < 6; i++) {
          float cx = -2425.f + i * 16.f;
          for (float cz : {296.f, 326.f}) {
            container(cm, {cx, y, cz}, true, ic[(i + (cz > 310 ? 3 : 0)) % 5], i + 1);
            if (fine) solidBox({cx, y, cz}, {cx + 12.2f, y + 2.61f, cz + 2.44f}, SF_METAL);
          }
        }
      }
      if (t.has(-2204, 220)) indDriveThruWarehouse({-2204, y, 220}, 42, 64, 8.2f, false, 0x626c72, fine, &tIndAirCargo);

      // Zone A2 South (z = 408..792): Meadowlands Salvage Yard + Crusher Workshop + Western Substation + Overhead Pipe Bridge across Airport Rd
      if (t.has(-2360, 520)) {
        indYardCrane({-2360, y, 520}, 18.f, 12.f, true, 0xb87620, fine);
        if (fine) {
          fence({-2436, y, 434}, {-2284, y, 434}, 2.4f);
          fence({-2436, y, 434}, {-2436, y, 608}, 2.4f);
          fence({-2284, y, 434}, {-2284, y, 608}, 2.4f);
        }
        MB cm = mb();
        for (int i = 0; i < 5; i++) {
          float cx = -2418.f + i * 14.f;
          container(cm, {cx, y, 514.f}, true, (i & 1) ? 0x685446 : 0x545e62, -1);
          if (fine) solidBox({cx, y, 514.f}, {cx + 12.2f, y + 2.61f, 516.44f}, SF_METAL);
        }
        // Scrap storage bins & crushed-metal mounds along north salvage apron
        for (int i = 0; i < 4; i++) {
          float bx = -2416.f + i * 28.f;
          cm.st = S(0x7c766e, M_STONE, .9f);
          cm.bbox({bx, y, 452}, {bx + 1.2f, y + 2.6f, 476}, 4);
          cm.st = S(i & 1 ? 0x5e4c40 : 0x50565a, M_ROOF, .95f);
          cm.cyl({bx + 13.f, y, 464}, {bx + 13.f, y + 3.8f, 464}, 7.2f, 1.2f, fine ? 12 : 7);
          if (fine) {
            solidBox({bx, y, 452}, {bx + 1.2f, y + 2.6f, 476}, SF_CONCRETE);
            solid(SOL_CYL, {bx + 13.f, 0, 464}, {6.4f, 0, 6.4f}, 0, y, y + 3.2f, y + 3.2f, SF_METAL);
          }
        }
      }
      if (t.has(-2360, 610)) indSawtoothFactory({-2360, y, 610}, 56, 28, 7.8f, 4, 0x7c4836, true, fine);
      if (t.has(-2218, 515)) indSubstation({-2218, y, 515}, 42, 34, fine);
      if (t.has(-2218, 595)) indTankFarm({-2218, y, 595}, 2, 2, 2.0f, 10.f, true, 0xd4d2ca, 0xc87a1c, fine);
      // Iconic overhead pipe bridge spanning Airport Rd at z = 560 (7.2m clearance!)
      if (t.has(AIRPORT_RD, 560)) indPipeBridge({AIRPORT_RD - 11.5f, Y, 560}, {AIRPORT_RD + 11.5f, Y, 560}, 7.2f, 3, fine);
      if (t.has(-2295, 695)) indDriveThruWarehouse({-2295, y, 695}, 64, 34, 9.0f, true, 0x7c5442, fine, &tIndFoundry);
      if (t.has(-2172, 735)) indHighMastLight({-2172, y, 735}, 15.f, fine);

      // Industrial streetlamps, traffic signals & utility pole lines
      if (fine) {
        poleLine(t, {AIRPORT_RD + HW + 1.2f, y, -1080}, {AIRPORT_RD + HW + 1.2f, y, IND_ST_S - 10}, 0, 701,
                 {BR_Z, AIRFIELD[1].z, IND_ST_M, NJ_ST[8], NJ_ST[9], IND_ST_S});
        poleLine(t, {IND_WEST_X + 16, y, IND_ST_S + HW + 1.2f}, {NJ_OLD_EDGE - 8, y, IND_ST_S + HW + 1.2f}, -PI / 2, 740, {AIRPORT_RD});
        if (t.has(AIRPORT_RD, BR_Z)) {
          prop(PR_SIGNAL, {AIRPORT_RD + HW + .8f, Y, BR_Z + 9.2f}, PI);
          prop(PR_SIGNAL, {AIRPORT_RD - HW - .8f, Y, BR_Z - 9.2f}, 0);
        }
        for (float sz : {IND_ST_M, NJ_ST[8], NJ_ST[9], IND_ST_S})
          if (t.has(AIRPORT_RD, sz)) {
            prop(PR_STOPSIGN, {AIRPORT_RD + HW + 1.2f, y, sz - HW - 4.5f}, 0);
            prop(PR_STOPSIGN, {AIRPORT_RD - HW - 1.2f, y, sz + HW + 4.5f}, PI);
          }
      }
      // Northern Reservoir Water Tank & Trailhead Turnaround at (AIRPORT_RD, -1280)
      if (t.has(AIRPORT_RD, -1285.f)) {
        MB m = mb();
        m.st = S(0x4a4a4e, M_ASPHALT, .92f);
        m.quad({AIRPORT_RD - 22, Y, -1264}, {AIRPORT_RD + 22, Y, -1264}, {AIRPORT_RD + 22, Y, -1312}, {AIRPORT_RD - 22, Y, -1312});
        // Steel municipal water tank on braced legs
        vec3 wt{AIRPORT_RD, Y, -1332.f};
        m.st = S(0x8a989c, M_METAL, .52f, 0, .5f);
        m.cyl(wt + vec3{0, 14, 0}, wt + vec3{0, 23, 0}, 8.5f, 8.5f, fine ? 20 : 10);
        m.cyl(wt + vec3{0, 23, 0}, wt + vec3{0, 26.5f, 0}, 8.7f, .5f, fine ? 20 : 10);
        m.st = S(0x525a5e, M_METAL, .58f);
        for (int i = 0; i < 6; i++) {
          float a = TAU * i / 6.f;
          m.cyl(wt + vec3{cosf(a) * 6.5f, 0, sinf(a) * 6.5f}, wt + vec3{cosf(a) * 5.8f, 14.5f, sinf(a) * 5.8f}, .38f, .32f, 6);
        }
        if (fine) {
          solid(SOL_CYL, {wt.x, 0, wt.z}, {8.5f, 0, 8.5f}, 0, Y, Y + 26.f, Y + 26.f, SF_METAL);
          prop(PR_PICNIC, {AIRPORT_RD - 16.f, Y, -1296.f}, 0);
          prop(PR_BENCH, {AIRPORT_RD + 16.f, Y, -1296.f}, PI / 2);
          prop(PR_LAMP, {AIRPORT_RD + 14.f, Y, -1272.f}, PI);
        }
      }
      if (t.has(AIRPORT_RD + 16, BR_Z + 14)) {
        vec3 post{AIRPORT_RD + 16, Y, BR_Z + 14};
        MB m = mb();
        m.st = S(0x696b6b, M_METAL);
        m.cyl(post, post + vec3{0, 4, 0}, .12f, .12f, 8);
        sign(post + vec3{.14f, 2, 4}, {0, 0, -8}, {0, 1.6f, 0}, tAirfield[1], .45f);
      }
      return;
    }
    bank(t, fine);
    lowBank(t, fine);
    noiseWall(t, fine);
    if (t.x0 >= xe) return;
    const float px1 = std::min(t.x1, xe);
    const float ZN_EXT = NJ_ST_N[1] - HW;  // -1356.5: north edge of playable Palisade North streets
    MB m = mb();
    const Finish pave = S(0xb0a99c, M_SIDEWALK, .92f);
    if (t.z0 < ZN_EXT) {
      std::vector<Rect> ground{{t.x0, px1, t.z0, std::min(t.z1, ZN_EXT)}};
      casinoStreets(t, fine, ground);
      for (Rect r : ground) grass(r.x0, r.x1, r.z0, r.z1, Y);
      if (t.z1 <= ZN_EXT) return;
    }
    if (t.z1 > ZS) {
      std::vector<Rect> ground{{t.x0, px1, std::max(t.z0, ZS), t.z1}};
      cutGround(ground, {PIT_X0, PIT_X1, PIT_Z0, PIT_Z1});
      cutGround(ground, {-1568, -1430, 488, 780});
      street_(t, {NJ_OLD_EDGE, Y, IND_ST_S}, {NJ_AV[0] - HW, Y, IND_ST_S}, HW, {NJ_AV[2], NJ_AV[0]}, fine, &ground);
      street_(t, {NJ_AV[0], Y, ZS}, {NJ_AV[0], Y, 820 + HW}, HW, {NJ_ST[9], IND_ST_S, 820}, fine, &ground);
      street_(t, {NJ_AV[0] + HW, Y, 820}, {xe, Y, 820}, HW, {}, false, &ground);
      for (Rect r : ground) grass(r.x0, r.x1, r.z0, r.z1, Y);
      quarry(t, fine);
      m.st = S(0x9a7448, M_ROOF, .95f);
      if (t.has(-1790, 425)) {
        m.quad({-1806, Y + .02f, 453}, {-1794, Y + .02f, 453}, {-1735, Y + .02f, 412}, {-1747, Y + .02f, 405});
        m.quad({-1747, Y + .02f, 405}, {-1735, Y + .02f, 412}, {-1733.5f, Y + .02f, 400}, {-1746.5f, Y + .02f, 400});
      }
    }
    woods(t, -1960, NJ_AV[2] - 15, -1390, ZN_EXT - 5, Y, 12, fine);
    woods(t, -1960, -1435, IND_ST_S + 20, 1200, Y, 13, fine);
    woods(t, -1405, -1388, 845, 1180, Y, 13, fine);
    woods(t, -1560, -1438, ZS + 10, 478, Y, 12, fine);
    woods(t, -1406, -1388, ZS + 12, 795, Y, 12, fine);
    woods(t, -1960, -1826, ZS + 10, 775, Y, 12, fine);
    // Quarry Operations & Aggregate Processing Yard (east of quarry pit, facing Boulevard East South)
    {
      Rect qbed{-1565, -1433, 492, 776};
      slabIn(t, -1568, -1430, 488, 780, Y, pave, fine, &qbed, S(0x52504c, M_ASPHALT, .94f));
      const float qy = Y + CURB;
      if (t.has(-1512, 620)) indAggregateHopper({-1512, qy, 620}, PI * .5f, fine);
      if (t.has(-1448, 718)) indWeighGate({-1448, qy, 718}, 0, fine, &tIndQuarry);
      if (t.has(-1546, 540)) indHighMastLight({-1546, qy, 540}, 15.f, fine);
      if (t.has(-1486, 535)) indDriveThruWarehouse({-1486, qy, 535}, 44, 26, 8.5f, true, 0x76746c, fine, &tIndQuarry);
      // Conical crushed-basalt & sand aggregate stockpiles + concrete divider bins + brick quarry dispatch office
      if (t.has(-1528, 718)) {
        MB qm = mb();
        for (int i = 0; i < 3; i++) {
          float sz = 682.f + i * 34.f;
          qm.st = S(i == 1 ? 0x9c8c72 : 0x726c66, M_ROOF, .95f);
          qm.cyl({-1536.f, qy, sz}, {-1536.f, qy + 6.8f + (i == 1 ? 1.4f : 0.f), sz}, 12.f, 1.4f, fine ? 16 : 8);
          qm.st = S(0x888278, M_STONE, .9f);
          qm.bbox({-1554, qy, sz - 16.f}, {-1518, qy + 2.4f, sz - 14.8f}, 4);
          if (fine) {
            solid(SOL_CYL, {-1536.f, 0, sz}, {10.5f, 0, 10.5f}, 0, qy, qy + 6.0f, qy + 6.0f, SF_DIRT);
            solidBox({-1554, qy, sz - 16.f}, {-1518, qy + 2.4f, sz - 14.8f}, SF_CONCRETE);
          }
        }
        // Brick quarry scale & dispatch house south of the weigh gate
        blk({-1486, qy, 742}, {-1462, qy + 4.8f, 764}, S(0x884434, M_BRICK, .9f), fine, SF_BRICK);
        panes({-1462, qy, 764}, {0, 0, -1}, {1, 0, 0}, 22, 5, 1, 2.2f, 1.4f, 1.2f, 3.2f, 849);
        if (fine) {
          fence({-1432, qy, 562}, {-1432, qy, 696}, 2.4f);
          fence({-1432, qy, 740}, {-1432, qy, 778}, 2.4f);
        }
      }
    }
    if (fine && t.meets(-1960, -1392, ZS, PIT_Z1 + 4)) {
      auto pf = [&](vec3 a, vec3 b) {
        vec3 d = norm(b - a);
        float L = len(b - a);
        for (float s = 0; s < L; s += 24) {
          vec3 p = a + d * s, q = a + d * std::min(L, s + 24);
          vec3 c = (p + q) * .5f;
          if (t.has(c.x, c.z)) {
            fence(p, q, 1.8f);
          }
        }
      };
      pf({PIT_X0 + 24, Y, PIT_Z0 - 2}, {PIT_X1 + 2, Y, PIT_Z0 - 2});
      pf({PIT_X1 + 2, Y, PIT_Z0 - 2}, {PIT_X1 + 2, Y, PIT_Z1 + 2});
    }
    // the street grid (including Northern Palisade Heights extension: Crestview Av & North Bluff Rd)
    std::vector<float> avs(NJ_AV, NJ_AV + 3), sts(NJ_ST, NJ_ST + 10);
    sts.push_back(NJ_ST_N[0]);
    sts.push_back(NJ_ST_N[1]);
    for (int i = 0; i < 3; i++) street_(t, {NJ_AV[i], Y, ZN_EXT}, {NJ_AV[i], Y, ZS}, HW, sts, fine);
    for (int k = 0; k < 2; k++)
      for (int i = 0; i < 2; i++)
        street_(t, {NJ_AV[i + 1] + HW, Y, NJ_ST_N[k]}, {NJ_AV[i] - HW, Y, NJ_ST_N[k]}, HW, {NJ_AV[i], NJ_AV[i + 1]}, fine);
    for (int k = 0; k < 10; k++) {
      for (int i = 0; i < 2; i++) {
        bool toll = k == 2 && i == 0;
        street_(t, {NJ_AV[i + 1] + HW, Y, NJ_ST[k]}, {NJ_AV[i] - HW, Y, NJ_ST[k]}, toll ? TOLL_HW : HW, {NJ_AV[i], NJ_AV[i + 1]}, fine);
      }
    }
    // Northern NJ plateau blocks (between -1350..-1220 and -1220..-1060)
    {
      const float znBand[3] = {NJ_ST_N[1], NJ_ST_N[0], NJ_ST[0]};
      // The cross streets end at the outer avenues: beyond them the verges of the blocks join up.
      for (int k = 0; k < 2; k++) {
        const float z0 = znBand[k] - HW, z1 = znBand[k] + HW;
        for (const Rect &c : {Rect{-1960, NJ_AV[2] - HW, z0, z1}, Rect{NJ_AV[0] + HW, xe, z0, z1}})
          if (t.meets(c.x0 - 3, c.x1 + 3, c.z0 - 3, c.z1 + 3)) slabIn(t, c.x0, c.x1, c.z0, c.z1, Y, pave, fine, &c, S(0x64763e, M_GRASS, .95f));
      }
      for (int k = 0; k < 2; k++) {
        float za = znBand[k] + HW, zb = znBand[k + 1] - HW;
        const float y = Y + CURB;
        // Column 0: Palisade Av .. Boulevard East
        Rect b0{NJ_AV[1] + HW, NJ_AV[0] - HW, za, zb};
        if (t.meets(b0.x0 - 3, b0.x1 + 3, b0.z0 - 3, b0.z1 + 3)) {
          Rect bed{b0.x0 + 3.4f, b0.x1 - 3.4f, b0.z0 + 3.4f, b0.z1 - 3.4f};
          slabIn(t, b0.x0, b0.x1, b0.z0, b0.z1, Y, pave, fine, &bed, S(0x64763e, M_GRASS, .95f));
          if (k == 1) {
            // North Palisade neighborhood park (east half) + homes (west half)
            homes(t, {b0.x0, b0.x0 + 62, b0.z0, b0.z1}, 60 + k, fine, 4 | 1 | 2);
            if (fine && t.has(b0.x1 - 26, (za + zb) * .5f)) {
              float cx = b0.x1 - 28, cz = (za + zb) * .5f;
              m.st = S(0x416859, M_ASPHALT, .9f);
              m.quad({cx - 9.5f, y + .02f, cz + 16}, {cx + 9.5f, y + .02f, cz + 16}, {cx + 9.5f, y + .02f, cz - 16},
                     {cx - 9.5f, y + .02f, cz - 16});
              basketballCourt(cx, cz, y + .02f, true, true);
              prop(PR_PICNIC, {cx - 18.f, y, cz + 12.f}, 0);
              prop(PR_BENCH, {cx + 14.f, y, cz}, PI / 2);
            }
            for (float gz = za + 14; gz < zb - 10; gz += 24)
              if (t.has(b0.x1 - 12, gz)) {
                Rng gr((int)gz);
                grove(b0.x1 - 12, y, gz, 8.f, fall(gr), (int)gz & 1023, fine);
              }
          } else {
            homes(t, b0, 62 + k, fine);
          }
        }
        // Column 1: Bergenline Av .. Palisade Av
        Rect b1{NJ_AV[2] + HW, NJ_AV[1] - HW, za, zb};
        if (t.meets(b1.x0 - 3, b1.x1 + 3, b1.z0 - 3, b1.z1 + 3)) {
          Rect bed{b1.x0 + 3.4f, b1.x1 - 3.4f, b1.z0 + 3.4f, b1.z1 - 3.4f};
          slabIn(t, b1.x0, b1.x1, b1.z0, b1.z1, Y, pave, fine, &bed, S(0x62723e, M_GRASS, .95f));
          homes(t, b1, 64 + k, fine);
        }
        // Column 2: West of Bergenline Av (-1960 .. NJ_AV[2]-HW)
        Rect b2{-1960, NJ_AV[2] - HW, za, zb};
        if (t.meets(b2.x0 - 3, b2.x1 + 3, b2.z0 - 3, b2.z1 + 3)) {
          Rect bed{b2.x0, b2.x1 - 3.4f, b2.z0 + 3.4f, b2.z1 - 3.4f};
          slabIn(t, b2.x0, b2.x1, b2.z0, b2.z1, Y, pave, fine, &bed, S(0x64763e, M_GRASS, .95f));
          homes(t, b2, 66 + k, fine, 8);
          woods(t, -1955, -1835, za + 6, zb - 6, y, 11, fine);
        }
        // Column 3: Cliff edge east of Boulevard East -> Palisade North Bluff Overlook
        Rect b3{NJ_AV[0] + HW, xe, za, zb};
        if (t.meets(b3.x0 - 3, b3.x1 + 3, b3.z0 - 3, b3.z1 + 3)) {
          Rect bed{b3.x0 + 4.4f, b3.x1, b3.z0 + 1, b3.z1 - 1};
          slabIn(t, b3.x0, b3.x1, b3.z0, b3.z1, Y, pave, fine, &bed, S(0x64763e, M_GRASS, .95f));
          if (k == 0 && t.has(-1392, -1285)) {
            const vec3 oc{-1392.f, y, -1285.f};
            m.st = S(0xb8a890, M_PAVER, .9f);
            m.quad({oc.x - 16, oc.y + .04f, oc.z + 22}, {oc.x + 5.5f, oc.y + .04f, oc.z + 22},
                   {oc.x + 5.5f, oc.y + .04f, oc.z - 22}, {oc.x - 16, oc.y + .04f, oc.z - 22});
            if (fine) {
              for (float dz : {-12.f, 0.f, 12.f}) {
                prop(PR_BINOCULARS, {oc.x + 3.2f, oc.y, oc.z + dz}, 0);
                prop(PR_BENCH, {oc.x - 2.f, oc.y, oc.z + dz + 4.f}, PI / 2);
              }
              prop(PR_LAMP, {oc.x - 12.f, Y, oc.z - 14.f}, PI);
              prop(PR_LAMP, {oc.x - 12.f, Y, oc.z + 14.f}, PI);
            }
          } else {
            for (float gz = za + 8; gz < zb - 6; gz += fine ? 11.f : 16.f) {
              Rng r((int)(gz * 17));
              float gx = -1392 - r.r(0, 12);
              if (t.has(gx, gz)) grove(gx, y, gz, r.r(6.5f, 9.5f), fall(r), (int)(gz * 3) & 1023, fine);
            }
          }
        }
      }
      if (fine) {
        for (int i = 0; i < 3; i++)
          for (int k = 0; k < 2; k++) {
            vec3 nd{NJ_AV[i], Y, NJ_ST_N[k]};
            if (!t.has(nd.x, nd.z)) continue;
            for (float s : {-1.f, 1.f}) {
              vec3 q{nd.x + s * (HW + 1.2f), Y + CURB, nd.z - s * (HW + 5)};
              if (i == 0 && s > 0 && q.x > NJ_AV[0]) continue;
              prop(PR_STOPSIGN, q, s > 0 ? 0 : PI);
            }
          }
      }
    }
    street_(t, {-1960, Y, BR_Z}, {NJ_AV[2] - HW, Y, BR_Z}, 8, {NJ_AV[2]}, fine);
    street_(t, {-1960, Y, NJ_ST[8]}, {NJ_AV[2] - HW, Y, NJ_ST[8]}, HW, {NJ_AV[2]}, fine);
    street_(t, {-1960, Y, NJ_ST[9]}, {NJ_AV[2] - HW, Y, NJ_ST[9]}, HW, {NJ_AV[2]}, fine);
    street_(t, {NJ_AV[0] + HW, Y, BR_Z}, {BR_X2 + 1, Y, BR_Z}, BR_HW, {}, false);
    street_(t, {NJ_AV[0] + HW, Y, NJ_ST[8]}, {xe, Y, NJ_ST[8]}, HW, {}, false);
    street_(t, {NJ_AV[0] + HW, Y, NJ_ST[4]}, {xe, Y, NJ_ST[4]}, 5, {}, false);
    for (int i = 0; i < 3; i++)
      for (int k = 0; k < 10; k++) {
        vec3 n{NJ_AV[i], Y, NJ_ST[k]};
        if (!t.has(n.x, n.z) || !fine) continue;
        bool sig = (i == 0 && (k == 2 || k == 8)) || (i == 1 && k == 2) || (i == 2 && (k == 2 || k == 5));
        if (sig) {
          float e = k != 2 ? HW + 5 : i == 0 ? 19 : i == 1 ? TOLL_HW : HW + 5, w = k == 2 && i == 0 ? TOLL_HW : k == 2 && i == 2 ? 8 : HW;
          prop(PR_SIGNAL, {n.x + HW + .8f, Y, n.z + e + .8f}, PI);
          prop(PR_SIGNAL, {n.x - HW - .8f, Y, n.z - w - .8f}, 0);
        } else {
          for (float s : {-1.f, 1.f}) {
            vec3 q{n.x + s * (HW + 1.2f), Y + CURB, n.z - s * (HW + 5)};
            if (i == 0 && s > 0 && q.x > NJ_AV[0]) continue;
            prop(PR_STOPSIGN, q, s > 0 ? 0 : PI);
          }
        }
      }
    // blocks
    struct Bk {
      int c, k;
      Rect r;
    };
    std::vector<Bk> bk;
    for (int k = 0; k < 9; k++) {
      float a = NJ_ST[k] + HW, b = NJ_ST[k + 1] - HW;
      bk.push_back({0, k, {NJ_AV[1] + HW, NJ_AV[0] - HW, k == 2 ? BR_Z + TOLL_HW : a, k == 1 ? BR_Z - TOLL_HW : b}});
      bk.push_back({1, k, {NJ_AV[2] + HW, NJ_AV[1] - HW, a, b}});
      bk.push_back({2,
                    k,
                    {-1960, NJ_AV[2] - HW,
                     k == 0   ? ZN
                     : k == 2 ? BR_Z + 8
                     : k == 1 ? NJ_ST[1]
                     : k == 8 ? NJ_ST[8] + HW
                              : NJ_ST[k],
                     k == 1   ? BR_Z - 8
                     : k == 7 ? NJ_ST[8] - HW
                     : k == 8 ? NJ_ST[9] - HW
                              : NJ_ST[k + 1]}});
      bk.push_back({3,
                    k,
                    {NJ_AV[0] + HW, xe,
                     k == 0   ? ZN
                     : k == 2 ? BR_Z + BR_HW
                     : k == 4 ? NJ_ST[4] + 5
                     : k == 8 ? NJ_ST[8] + HW
                              : NJ_ST[k],
                     k == 1   ? BR_Z - BR_HW
                     : k == 3 ? NJ_ST[4] - 5
                     : k == 7 ? NJ_ST[8] - HW
                     : k == 8 ? ZS
                              : NJ_ST[k + 1]}});
    }
    for (auto &q : bk) {
      const Rect &b = q.r;
      if (!t.meets(b.x0 - 3, b.x1 + 3, b.z0 - 3, b.z1 + 3)) continue;
      const float y = Y + CURB;
      int id = q.c * 10 + q.k;
      const bool lotted = id == 2 || id == 11 || id == 12 || id == 17 || id == 18;
      Rect bed{b.x0 + 3.4f, b.x1 - 3.4f, b.z0 + 3.4f, b.z1 - 3.4f};
      if (q.c == 2) bed = {b.x0, b.x1 - 3.4f, b.z0 + (q.k == 0 || q.k == 2 ? 3.4f : 0), b.z1 - (q.k == 1 || q.k == 8 ? 3.4f : 0)};
      if (q.c == 3) bed = {b.x0 + 4.4f, b.x1, b.z0 + 1, b.z1 - 1};
      slabIn(t, b.x0, b.x1, b.z0, b.z1, Y, pave, fine, &bed, lotted ? S(0x48484a, M_ASPHALT, .95f) : S(q.k & 1 ? 0x62723e : 0x64763e, M_GRASS, .95f));
      vec3 c{(b.x0 + b.x1) * .5f, y, (b.z0 + b.z1) * .5f};
      switch (id) {
        case 1:
          motel(t, {b.x0 + 40, y, b.z0 + 24}, fine);
          homes(t, {b.x0, b.x0 + 76, b.z0 + 62, b.z1}, id, fine, 4 | 8);
          homes(t, {b.x0 + 78, b.x1, b.z0, b.z0 + 42}, id + 50, fine, 1);
          gasStation(t, {b.x1 - 25, y, b.z1 - 21}, fine);
          break;
        case 2:
          carPark(t, {b.x0 + 4, b.x1 - 4, b.z0 + 4, b.z1 - 50}, y, .35f, 7, fine, {b.z0 + 40, b.z0 + 54});
          diner(t, {b.x1 - 30, y, b.z0 + 22}, fine);
          carWash(t, {b.x0 + 26, y, b.z0 + 16}, fine);
          homes(t, {b.x0, b.x1, b.z1 - 45, b.z1}, id, fine, 2);
          break;
        case 5:
          church(t, {b.x1 - 24, y, b.z0 + 32}, fine);
          clinicBuilding(t, {b.x0 + 22, y, -180}, fine);
          homes(t, {b.x0 + 48, b.x1, b.z0 + 60, b.z1}, id, fine, 2 | 8);
          homes(t, {b.x0, b.x0 + 62, b.z0, b.z0 + 60}, id + 50, fine, 1);
          break;
        case 7:
          ballPark(t, b, fine);
          break;
        case 11:
          carPark(t, {b.x0 + 4, b.x1 - 4, b.z0 + 28, b.z1 - 4}, y, .42f, 11, fine, {b.z0 + 44, b.z0 + 56, b.z0 + 74, b.z0 + 86, b.z0 + 104, b.z0 + 116});
          stripMall(t, {c.x, y, b.z0 + 24}, 126, fine);
          if (t.has(b.x1 - 12, b.z1 - 10)) poleSign({b.x1 - 12, y, b.z1 - 10}, 0, 6, 7, tTown[22], 6, fine);
          if (fine) {
            for (float x = b.x0 + 24; x < b.x1; x += 38)
              for (float z : {b.z0 + 65, b.z0 + 95})
                if (t.has(x, z)) prop(PR_LAMP, {x, Y, z}, PI / 2);
            if (t.has(c.x + 30, b.z0 + 95)) kicker(c.x + 30, b.z0 + 95, PI / 2, 2.6f, 1.8f, 1.2f, y + .03f);
          }
          break;
        case 12:
          mainStreet(t, {b.x0 + 3.4f, y, b.z0 + 5}, {0, 0, 1}, {-1, 0, 0}, b.z1 - b.z0 - 10, 21, fine);
          mainStreet(t, {b.x1 - 3.4f, y, b.z1 - 5}, {0, 0, -1}, {1, 0, 0}, b.z1 - b.z0 - 10, 33, fine);
          mainStreet(t, {b.x0 + 24, y, b.z1 - 3.4f}, {1, 0, 0}, {0, 0, 1}, b.x1 - b.x0 - 48, 47, fine);
          carPark(t, {b.x0 + 24, b.x1 - 24, b.z0 + 4, b.z1 - 24}, y, .5f, 12, fine, {b.z0 + 20, b.z0 + 34, b.z0 + 58, b.z0 + 72});
          break;
        case 14:
          if (t.has(b.x0 + 34, b.z0 + 40)) townTower({b.x0 + 34, y, b.z0 + 40}, fine);
          fireHouse(t, {b.x1 - 30, y, b.z1 - 20}, fine);
          skatePark(t, {b.x1 - 21.6f, y, b.z0 + 79}, fine);
          homes(t, {b.x0 + 66, b.x1, b.z0, b.z0 + 60}, id, fine, 1);
          homes(t, {b.x0, b.x1 - 62, b.z0 + 80, b.z1}, id + 50, fine, 2);
          break;
        case 15:
          policeStation(t, {b.x0 + 22, y, -180}, fine);
          homes(t, {b.x0 + 48, b.x1, b.z0, b.z1}, id, fine, 1 | 2 | 8);
          break;
        case 17:
          bodyShop(t, b, fine);
          break;
        case 18:
          carPark(t, {b.x0 + 4, b.x1 - 4, b.z0 + 60, b.z0 + 84}, y, .4f, 18, fine, {b.z0 + 66, b.z0 + 78});
          for (int s = 0; s < 2; s++) {
            float z0 = s ? b.z0 + 90 : b.z0 + 8, z1 = z0 + 48;
            vec3 mid{c.x, y, (z0 + z1) * .5f};
            if (t.has(mid.x, mid.z)) {
              shed(b.x0 + 12, b.x1 - 12, z0, z1, y, 9.5f, s ? 0x7a8a8c : 0xb0a088, 0x4a4a48, fine, true);
              docks({s ? b.x1 - 14 : b.x0 + 14, y, s ? z0 : z1}, {s ? -1.f : 1.f, 0, 0}, {0, 0, s ? -1.f : 1.f}, b.x1 - b.x0 - 28, 10, 4.4f, 4.2f,
                    fine ? 2 : -1);
              say(32 + s, {b.x0 + 30, y + 6.4f, z1 + .1f}, {18, 0, 0}, 3);
              billboard({c.x, y + 9.5f, mid.z}, 16, 7, s ? PI / 2 : -PI / 2, 3 + s, 2.4f);
            }
          }
          if (t.has(c.x - 24, b.z0 + 73)) indPipeBridge({c.x - 24, y, b.z0 + 55}, {c.x - 24, y, b.z0 + 91}, 6.8f, 2, fine);
          if (t.has(b.x0 + 8, b.z0 + 72)) indHighMastLight({b.x0 + 8, y, b.z0 + 72}, 15.f, fine);
          homes(t, {b.x0, b.x1, b.z1 - 42, b.z1}, id, fine, 2);
          break;
        default:
          if (q.c == 2) {
            homes(t, {b.x0, b.x1, b.z0, b.z1}, id, fine, 8);
            if (q.k != 2 && q.k != 3)
              homes(t, {-1960, -1826, b.z0, b.z1}, id + 50, fine, 8);
            else {
              woods(t, -1960, -1834, b.z0 + 2, b.z1 - 2, y, 11, fine);
              site(t, fine);
            }
          } else if (q.c == 3) {
            for (float z = b.z0 + 6; z < b.z1 - 4; z += fine ? 10.f : 15.f) {
              Rng r((int)(z * 13));
              float gx = -1392 - r.r(0, 12);
              if (t.has(gx, z) && fabsf(z + 560) > 30) grove(gx, y, z, r.r(6, 9.5f), fall(r), (int)(z * 3) & 1023, fine);
            }
          } else
            homes(t, b, id, fine);
      }
    }
    tollPlaza(t, fine);
    overpass(t, fine);
    lookout(t, fine);
    greenGantry(t, fine);
    // railing along the brink, with one gap where Duer Place runs out over the edge
    if (px1 > -1400) {
      std::vector<vec3> p;
      auto put = [&]() {
        if (p.size() > 1) {
          Way w(p);
          if (fine) {
            for (size_t i = 0; i + 1 < p.size(); i++)
              prop(PR_CLIFF_RAIL, (p[i] + p[i + 1]) * .5f, atan2f(p[i + 1].z - p[i].z, p[i + 1].x - p[i].x));
          } else {
            MB q = mb();
            q.st = S(0x2c3a34, M_METAL, .5f);
            for (size_t i = 0; i + 1 < p.size(); i++)
              q.quad(p[i] + vec3{0, .8f, 0}, p[i + 1] + vec3{0, .8f, 0}, p[i + 1] + vec3{0, 1.05f, 0}, p[i] + vec3{0, 1.05f, 0});
          }
        }
        p.clear();
      };
      const float st = fine ? 2.5f : 15.f;
      for (float z = t.z0; z <= t.z1 + .01f; z += st) {
        bool gap = fabsf(z - BR_Z) < 17 || fabsf(z - NJ_ST[4]) < 5.5f || (z > 188 && z < 212) || (z > 806 && z < 834) || z < ZN_EXT || z > 1030;
        if (gap) {
          put();
          continue;
        }
        p.push_back({std::min(brink(z) - .8f, -1377.f), Y, z});
      }
      put();
    }
    if (t.has(-1384, NJ_ST[4])) {
      float bx = brink(NJ_ST[4]);
      MB q = mb();
      vec3 a{bx - 15, Y + .02f, NJ_ST[4]}, b{bx + .6f, Y + 3.4f, NJ_ST[4]};
      Way w({a, b});
      ribbon(w, 0, 1, -4, 4, .02f, S(0xc49a62, M_PLY, .6f));
      q.st = S(0x8d6a40, M_WOOD, .8f);
      for (float s : {-4.f, 4.f}) q.quad({a.x, Y, a.z + s}, {b.x, Y, b.z + s}, {b.x, b.y, b.z + s}, {a.x, a.y, a.z + s});
      q.quad({b.x, Y - 2, b.z + 4}, {b.x, Y - 2, b.z - 4}, {b.x, b.y, b.z - 4}, {b.x, b.y, b.z + 4});
      for (int k = 0; k < 7; k++) {
        q.st = S(k & 1 ? 0xf2efe8 : 0xd8301f, M_PLAIN, .6f);
        q.quad({b.x - .5f, b.y + .02f - .11f, b.z - 4 + (k + 1) * 8 / 7.f}, {b.x, b.y + .03f, b.z - 4 + (k + 1) * 8 / 7.f},
               {b.x, b.y + .03f, b.z - 4 + k * 8 / 7.f}, {b.x - .5f, b.y + .02f - .11f, b.z - 4 + k * 8 / 7.f});
      }
      if (fine) {
        slope(a, b, 4, 2, .02f, SF_WOOD);
        for (float s : {-5.5f, 5.5f}) {
          prop(PR_SAWHORSE, {-1405, Y, NJ_ST[4] + s}, 0);
          prop(PR_CONE, {a.x, Y, a.z + s * .9f});
        }
      }
    }
    if (!fine) return;
    for (int i = 0; i < 3; i++) {
      poleLine(t, {NJ_AV[i] - HW - .7f, Y + CURB, ZN + 6}, {NJ_AV[i] - HW - .7f, Y + CURB, ZS - 6}, 0, i * 50, sts);
    }
    for (int k = 0; k < 10; k++)
      for (int i = 0; i < 2; i++) {
        float a = NJ_AV[i + 1] + HW + 12, b = NJ_AV[i] - HW - 12, hw = k == 2 && i == 0 ? TOLL_HW : HW;
        Rng r(k * 7 + i);
        for (float x = a; x < b; x += 14) {
          float z = NJ_ST[k] + hw + 1.3f;
          if (t.has(x, z)) {
            if ((int)((x - a) / 14) % 3 == 0)
              prop(PR_LAMP, {x, Y, z - .7f}, -PI / 2);
            else if (hw < 10)
              grove(x, Y + CURB, z, r.r(5.5f, 8), fall(r), (int)(x + z) & 1023, true);
          }
          z = NJ_ST[k] - hw - 1.3f;
          if (t.has(x + 7, z)) {
            if (r.chance(.2f))
              prop(PR_HYDRANT, {x + 7, Y + CURB, z + .4f});
            else if (hw < 10)
              grove(x + 7, Y + CURB, z, r.r(5.5f, 8), fall(r), (int)(x - z) & 1023, true);
          }
        }
      }
    for (float z = ZN + 20; z < ZS; z += 36)
      if (t.has(-1408, z) && fabsf(z - BR_Z) > 14 && fabsf(z - NJ_ST[8]) > 9 && fabsf(z - NJ_ST[4]) > 9) {
        prop(PR_LAMP, {NJ_AV[0] + HW + .5f, Y, z}, PI);
        prop(PR_BENCH, {-1389, Y + CURB, z + 12}, PI / 2);
      }
  }
  void jerseyNear(float x0, float x1, float z0, float z1) {
    jersey({x0, x1, z0, z1}, true);
    extVignettesIn(VZ_JERSEY, x0, x1, z0, z1, true);
  }
  void jerseyFar(float x0, float x1, float z0, float z1) {
    jersey({x0, x1, z0, z1}, false);
    extVignettesIn(VZ_JERSEY, x0, x1, z0, z1, false);
  }
  // ---- small playable-ready watercraft (motorboats, center-console skiffs, daysailers, jet skis) ----
  // Player height is ~1.75 m, WATER_Y = -2.2 m. Local +x = bow, x = 0 = stern, +z = starboard.
  enum SmallBoatKind { SB_RUNABOUT = 0, SB_SKIFF = 1, SB_SAILBOAT = 2, SB_JETSKI = 3, SB_N = 4 };

  static float smallHullW(float t, float B, float full, float stern) {
    float q = t < full ? 0.f : (t - full) / (1.f - full);
    return B * .5f * powf(std::max(0.f, 1.f - q * q), .72f) * lerp(stern, 1.f, smooth(0.f, .16f, t));
  }

  // Open-cockpit V-hull with boot stripe, hull accent stripe, rubber rub-rail, foredeck, side gunwales, and recessed cockpit liner.
  static void smallHull(MB &m, float L, float B, float gunY, float soleY, float draft, float rake, float sheer, float full, float stern,
                        float deckStart, float aftDeck, float coamW, unsigned hullC, unsigned stripeC, unsigned bootC, unsigned deckC, unsigned soleC,
                        int segs) {
    auto P = [&](float t, float v, float s) {
      float f = full - .08f * (1.f - v), q = t < f ? 0.f : (t - f) / (1.f - f);
      float w = B * .5f * powf(std::max(0.f, 1.f - q * q), lerp(1.12f, .72f, v)) * lerp(stern, 1.f, smooth(0.f, .16f, t)) *
                lerp(.68f, 1.f, smooth(0.f, .45f, v));
      return vec3{t * (L - rake * (1.f - v)), lerp(WATER_Y - draft, gunY + sheer * t * t, v), s * std::max(w, .03f)};
    };
    const float hTot = (gunY - (WATER_Y - draft));
    const float vBoot = clampf((draft + .12f) / std::max(.1f, hTot), .15f, .55f);
    const float vStr0 = clampf(vBoot + .20f * (1.f - vBoot), vBoot + .04f, .72f);
    const float vStr1 = clampf(vStr0 + .12f * (1.f - vBoot), vStr0 + .04f, .82f);
    // Outer hull bands: antifouling boot, main hull, accent stripe, upper sheer lip
    for (float s : {-1.f, 1.f}) {
      const float va[4] = {0.f, vBoot, vStr0, vStr1}, vb[4] = {vBoot, vStr0, vStr1, 1.f};
      const Finish ff[4] = {S(bootC, M_METAL, .58f), S(hullC, M_CARPAINT, .30f), S(stripeC, M_CARPAINT, .28f), S(hullC, M_CARPAINT, .30f)};
      for (int k = 0; k < 4; k++) {
        m.st = ff[k];
        patch(m, segs, 1, [&](float u, float v) { return P(s > 0 ? u : 1.f - u, lerp(va[k], vb[k], v), s); }, {0, 0, L, gunY});
      }
    }
    // Stern transom
    m.st = S(hullC, M_CARPAINT, .32f);
    for (int k = 0; k < 3; k++) m.quad(P(0, k / 3.f, -1), P(0, k / 3.f, 1), P(0, (k + 1) / 3.f, 1), P(0, (k + 1) / 3.f, -1));
    // Rubber rub-rail wrapping around the gunwale edge
    m.st = S(0x1b1d20, M_RUBBER, .86f);
    for (int i = 0; i < segs; i++) {
      float a = (float)i / segs, b = (i + 1.f) / segs;
      for (float s : {-1.f, 1.f}) {
        vec3 p0 = P(a, 1.f, s), p1 = P(b, 1.f, s);
        m.cyl(p0 + vec3{0, -.02f, s * .018f}, p1 + vec3{0, -.02f, s * .018f}, .032f, .032f, 5, false);
      }
    }
    // Foredeck (deckStart .. 1.0)
    m.st = S(deckC, M_CARPAINT, .38f);
    for (int i = 0; i < 5; i++) {
      float a = lerp(deckStart, 1.f, i / 5.f), b = lerp(deckStart, 1.f, (i + 1.f) / 5.f);
      float wa = smallHullW(a, B, full, stern), wb = smallHullW(b, B, full, stern);
      m.quad({a * L, gunY + sheer * a * a, wa}, {b * L, gunY + sheer * b * b, wb}, {b * L, gunY + sheer * b * b, -wb},
             {a * L, gunY + sheer * a * a, -wa});
    }
    // Aft transom deck (0 .. aftDeck)
    if (aftDeck > .01f) {
      float w0 = smallHullW(0.f, B, full, stern), w1 = smallHullW(aftDeck, B, full, stern);
      m.quad({0, gunY, w0}, {aftDeck * L, gunY + sheer * aftDeck * aftDeck, w1}, {aftDeck * L, gunY + sheer * aftDeck * aftDeck, -w1}, {0, gunY, -w0});
    }
    // Port & starboard gunwale strips + recessed cockpit liner walls
    int cSegs = std::max(3, segs / 2);
    for (int i = 0; i < cSegs; i++) {
      float a = lerp(aftDeck, deckStart, (float)i / cSegs), b = lerp(aftDeck, deckStart, (i + 1.f) / cSegs);
      float ya = gunY + sheer * a * a, yb = gunY + sheer * b * b;
      float wa = smallHullW(a, B, full, stern), wb = smallHullW(b, B, full, stern);
      float ia = std::max(.22f, wa - coamW), ib = std::max(.22f, wb - coamW);
      m.st = S(deckC, M_CARPAINT, .38f);
      // Starboard gunwale top (+z)
      m.quad({a * L, ya, wa}, {b * L, yb, wb}, {b * L, yb, ib}, {a * L, ya, ia});
      // Port gunwale top (-z)
      m.quad({a * L, ya, -ia}, {b * L, yb, -ib}, {b * L, yb, -wb}, {a * L, ya, -wa});
      // Inner cockpit walls
      m.st = S(0xe8e5dc, M_PLAIN, .55f);
      m.quad({b * L, soleY, ib}, {a * L, soleY, ia}, {a * L, ya, ia}, {b * L, yb, ib});
      m.quad({a * L, soleY, -ia}, {b * L, soleY, -ib}, {b * L, yb, -ib}, {a * L, ya, -ia});
      // Cockpit sole (non-slip / teak floor)
      m.st = S(soleC, soleC == 0xb49668 ? M_WOOD : M_PLAIN, .78f);
      m.quad({a * L, soleY, ia}, {b * L, soleY, ib}, {b * L, soleY, -ib}, {a * L, soleY, -ia});
    }
    // Cockpit front & rear bulkheads
    float wf = std::max(.22f, smallHullW(deckStart, B, full, stern) - coamW);
    float wr = std::max(.22f, smallHullW(aftDeck, B, full, stern) - coamW);
    m.st = S(0xe8e5dc, M_PLAIN, .55f);
    m.quad({deckStart * L, soleY, -wf}, {deckStart * L, soleY, wf}, {deckStart * L, gunY + sheer * deckStart * deckStart, wf},
           {deckStart * L, gunY + sheer * deckStart * deckStart, -wf});
    m.quad({aftDeck * L, soleY, wr}, {aftDeck * L, soleY, -wr}, {aftDeck * L, gunY + sheer * aftDeck * aftDeck, -wr},
           {aftDeck * L, gunY + sheer * aftDeck * aftDeck, wr});
  }

  // Detailed transom-mounted outboard motor (cowling, accent band, lower leg, cavitation plate, prop).
  static void outboardMotor(MB &m, float transomY, unsigned cowlC, unsigned bandC, float scale = 1.f) {
    // Mounting bracket on transom
    m.st = S(0x2a2d32, M_METAL, .42f, 0, .7f);
    m.bbox({-.14f * scale, transomY - .26f * scale, -.11f * scale}, {.06f * scale, transomY + .06f * scale, .11f * scale});
    // Mid-section leg & lower gearcase extending into the water
    m.st = S(0x23262b, M_METAL, .36f, 0, .65f);
    m.bbox({-.30f * scale, WATER_Y - .28f * scale, -.065f * scale}, {-.10f * scale, transomY + .10f * scale, .065f * scale});
    // Anti-cavitation plate + torpedo hub + propeller
    m.bbox({-.42f * scale, WATER_Y - .14f * scale, -.13f * scale}, {-.08f * scale, WATER_Y - .10f * scale, .13f * scale});
    m.cyl({-.42f * scale, WATER_Y - .22f * scale, 0}, {-.12f * scale, WATER_Y - .22f * scale, 0}, .055f * scale, .04f * scale, 7);
    m.st = S(0xb8bec4, M_METAL, .24f, 0, .85f);
    for (int b = 0; b < 3; b++) {
      float a = b * TAU / 3.f;
      vec3 d{0, cosf(a) * .13f * scale, sinf(a) * .13f * scale};
      m.cyl({-.44f * scale, WATER_Y - .22f * scale, 0}, vec3{-.45f * scale, WATER_Y - .22f * scale, 0} + d, .024f * scale, .016f * scale, 4, false);
    }
    // Engine cowling + sporty accent stripe
    m.st = S(cowlC, M_CARPAINT, .26f);
    m.roundBox({-.22f * scale, transomY + .30f * scale, 0}, {.22f * scale, .21f * scale, .16f * scale}, .07f * scale);
    m.st = S(bandC, M_CARPAINT, .28f);
    m.bbox({-.43f * scale, transomY + .25f * scale, -.165f * scale}, {-.01f * scale, transomY + .33f * scale, .165f * scale});
  }

  // Helm steering wheel + throttle control lever.
  static void steeringHelm(MB &m, vec3 c, float r = .17f) {
    // Steering column
    m.st = S(0x2a2d32, M_METAL, .35f, 0, .75f);
    m.cyl(c + vec3{.14f, -.04f, 0}, c, .036f, .028f, 6, false);
    // Wheel rim (6 segments) + 3 spokes
    m.st = S(0x181a1d, M_RUBBER, .82f);
    for (int i = 0; i < 6; i++) {
      float a0 = i * TAU / 6.f, a1 = (i + 1) * TAU / 6.f;
      vec3 p0 = c + vec3{-.03f, cosf(a0) * r, sinf(a0) * r};
      vec3 p1 = c + vec3{-.03f, cosf(a1) * r, sinf(a1) * r};
      m.cyl(p0, p1, .018f, .018f, 5, false);
    }
    m.st = S(0xc8ced4, M_METAL, .18f, 0, .9f);
    for (int i = 0; i < 3; i++) {
      float a = i * TAU / 3.f + .5f;
      m.cyl(c + vec3{-.02f, 0, 0}, c + vec3{-.03f, cosf(a) * r, sinf(a) * r}, .012f, .012f, 4, false);
    }
    // Side throttle lever + red knob
    m.st = S(0xbec4ca, M_METAL, .22f, 0, .85f);
    m.cyl(c + vec3{.04f, -.06f, .24f}, c + vec3{.09f, .08f, .24f}, .012f, .012f, 5, false);
    m.st = S(0xb82424, M_PLAIN, .4f);
    m.ball(c + vec3{.09f, .09f, .24f}, {.024f, .024f, .032f}, 5, 4);
  }

  // Orange maritime life ring mounted vertically on a console or stern rail.
  static void lifeRing(MB &m, vec3 c, bool alongX, float r = .22f) {
    for (int i = 0; i < 8; i++) {
      float a0 = i * TAU / 8.f, a1 = (i + 1) * TAU / 8.f;
      m.st = S((i & 1) ? 0xe85a1c : 0xf4f2ea, M_PLAIN, .55f);
      vec3 o0 = alongX ? vec3{cosf(a0) * r, sinf(a0) * r, 0} : vec3{0, sinf(a0) * r, cosf(a0) * r};
      vec3 o1 = alongX ? vec3{cosf(a1) * r, sinf(a1) * r, 0} : vec3{0, sinf(a1) * r, cosf(a1) * r};
      m.cyl(c + o0, c + o1, .045f, .045f, 5, false);
    }
  }

  // Cleats, port/starboard nav lights, and stern white pole light.
  static void boatHardware(MB &m, float L, float B, float gunY, float sheer, float full, float stern, bool sternPole) {
    // Bow & stern chrome cleats
    m.st = S(0xd0d5da, M_METAL, .18f, 0, .92f);
    m.bbox({L * .86f - .09f, gunY + sheer * .74f, -.03f}, {L * .86f + .09f, gunY + sheer * .74f + .045f, .03f});
    for (float s : {-1.f, 1.f}) {
      float ws = smallHullW(.06f, B, full, stern) - .09f;
      m.bbox({L * .06f - .08f, gunY, s * ws - .025f}, {L * .06f + .08f, gunY + .04f, s * ws + .025f});
    }
    // Port (red) and starboard (green) navigation lamps near bow
    float wb = smallHullW(.80f, B, full, stern) - .06f;
    float yb = gunY + sheer * .64f + .03f;
    m.st = S(0xd82820, M_GLOW, .35f, .45f);
    m.ball({L * .80f, yb, -wb}, {.04f, .028f, .028f}, 5, 4);
    m.st = S(0x1ec854, M_GLOW, .35f, .45f);
    m.ball({L * .80f, yb, wb}, {.04f, .028f, .028f}, 5, 4);
    // White stern anchor light pole
    if (sternPole) {
      float ws = smallHullW(.04f, B, full, stern) - .10f;
      m.st = S(0xc8ced4, M_METAL, .22f, 0, .9f);
      m.cyl({L * .04f, gunY, ws}, {L * .04f, gunY + .72f, ws}, .012f, .010f, 5, false);
      m.st = S(0xfff4d8, M_GLOW, .3f, .55f);
      m.ball({L * .04f, gunY + .74f, ws}, {.032f, .038f, .032f}, 5, 4);
    }
  }

  // Painted boat name decals on both hull sides (and optionally on the transom), with automatic contrast tint.
  static void boatNameDecals(MB &m, float L, float B, float gunY, float sheer, float full, float stern, int nameIdx, unsigned hullC, bool onTransom) {
    vec3 hc = rgb(hullC);
    bool darkHull = (hc.x * .299f + hc.y * .587f + hc.z * .114f) < .45f;
    vec3 tint = darkHull ? rgb(0xf4f0e4) : rgb(0x162436);
    float t0 = .20f, t1 = .56f;
    float w = std::min((t1 - t0) * L, 1.48f);
    float h = w * .155f;
    float y0 = gunY - h - .06f;
    float zSide = smallHullW((t0 + t1) * .5f, B, full, stern) + .022f;
    float xStart = L * .20f;
    decal(m, {xStart, y0, zSide}, {w, 0, 0}, {0, h, 0}, tSay[nameIdx], 0, tint);
    decal(m, {xStart + w, y0, -zSide}, {-w, 0, 0}, {0, h, 0}, tSay[nameIdx], 0, tint);
    if (onTransom) {
      float wt = std::min(smallHullW(0.f, B, full, stern) * 1.10f, 1.05f);
      float ht = wt * .155f;
      decal(m, {-.025f, gunY - ht - .08f, -wt * .5f}, {0, 0, wt}, {0, ht, 0}, tSay[nameIdx], 0, tint);
    }
  }

  // Unified player-scaled small watercraft builder.
  // kind: SB_RUNABOUT (0), SB_SKIFF (1), SB_SAILBOAT (2), SB_JETSKI (3), or -1 to choose deterministically from seed.
  void smallBoat(vec3 p, float yaw, int kind, int seed, bool fine) {
    Rng r(seed + 17);
    if (kind < 0 || kind >= SB_N) {
      float u = r.f();
      kind = u < .30f ? SB_RUNABOUT : u < .58f ? SB_SKIFF : u < .84f ? SB_SAILBOAT : SB_JETSKI;
    }
    MB m = mb();
    m.X = mAt(p, yaw);

    // Fall 2002 NYC/NJ authentic marine palettes (hull, accent stripe, seat/canvas, boot)
    static const unsigned HULL_C[] = {0xf2f0ea, 0xeae5d8, 0xf4f4f0, 0x1d3557, 0x7a1f24, 0x224a38, 0x3b5872, 0xd8d4c8};
    static const unsigned ACCENT_C[] = {0x1b3c6e, 0x9e2222, 0x1e5a3e, 0x1b7278, 0xc87a1c, 0x2a3444, 0xd8a61c, 0x7a2428};
    static const unsigned CANVAS_C[] = {0x1a345c, 0x1e5238, 0x7e2226, 0x384452, 0xb8a88a};
    static const int SAIL_NAMES[] = {40, 41, 44, 45, 46, 47};
    static const int MOTOR_NAMES[] = {42, 43, 44, 46, 48, 50};
    static const int JET_NAMES[] = {43, 49, 50, 51};
    const int nameIdx = kind == SB_SAILBOAT ? SAIL_NAMES[r.i(6)] : kind == SB_JETSKI ? JET_NAMES[r.i(4)] : MOTOR_NAMES[r.i(6)];

    if (kind == SB_JETSKI) {
      // ---- 1. JET SKI / PERSONAL WATERCRAFT (~3.1 m long, ~1.22 m wide, player straddles saddle) ----
      const float L = r.r(3.0f, 3.25f), B = r.r(1.18f, 1.26f);
      const float gunY = WATER_Y + .40f, soleY = WATER_Y + .24f;
      static const unsigned JS_TOP[] = {0xf2f0ea, 0xf4f4f0, 0xe8e4d8, 0x1b4a78, 0xb82424, 0xe2ae1a};
      static const unsigned JS_ACC[] = {0x1b7a7e, 0xb82424, 0x1f4a8a, 0xe2ae1a, 0x26323e, 0xd85a1c};
      unsigned topC = JS_TOP[r.i(6)], accC = JS_ACC[r.i(6)], botC = r.chance(.5f) ? 0x1e2228 : accC;

      if (!fine) {
        m.st = S(topC, M_CARPAINT, .30f);
        m.quad({0, gunY, B * .44f}, {L * .65f, gunY, B * .5f}, {L, gunY + .18f, 0}, {L, gunY + .18f, 0});
        m.quad({L * .65f, gunY, -B * .5f}, {0, gunY, -B * .44f}, {L, gunY + .18f, 0}, {L, gunY + .18f, 0});
        m.st = S(accC, M_CARPAINT, .30f);
        m.box({L * .52f, gunY + .22f, 0}, {L * .24f, .18f, B * .24f}, 4);
        return;
      }

      // Sculpted V-hull
      auto JP = [&](float t, float v, float s) {
        float q = t < .48f ? 0.f : (t - .48f) / .52f;
        float w = B * .5f * powf(std::max(0.f, 1.f - q * q), lerp(1.15f, .68f, v)) * lerp(.82f, 1.f, smooth(0.f, .15f, t)) *
                  lerp(.65f, 1.f, smooth(0.f, .5f, v));
        return vec3{t * (L - .28f * (1.f - v)), lerp(WATER_Y - .24f, gunY + .16f * t * t, v), s * std::max(w, .025f)};
      };
      for (float s : {-1.f, 1.f}) {
        m.st = S(botC, M_CARPAINT, .32f);
        patch(m, 8, 1, [&](float u, float v) { return JP(s > 0 ? u : 1.f - u, lerp(0.f, .65f, v), s); }, {0, 0, L, gunY});
        m.st = S(topC, M_CARPAINT, .26f);
        patch(m, 8, 1, [&](float u, float v) { return JP(s > 0 ? u : 1.f - u, lerp(.65f, 1.f, v), s); }, {0, 0, L, gunY});
      }
      // Stern transom + recessed jet pump nozzle
      m.st = S(botC, M_CARPAINT, .35f);
      m.quad(JP(0, 0, -1), JP(0, 0, 1), JP(0, 1, 1), JP(0, 1, -1));
      m.st = S(0x1c1e22, M_METAL, .40f, 0, .7f);
      m.cyl({-.10f, WATER_Y - .02f, 0}, {.05f, WATER_Y - .02f, 0}, .085f, .07f, 7);
      // Full-perimeter black rubber bumper rub-rail
      m.st = S(0x181a1d, M_RUBBER, .88f);
      for (int i = 0; i < 8; i++) {
        float a = i / 8.f, b = (i + 1.f) / 8.f;
        for (float s : {-1.f, 1.f}) m.cyl(JP(a, 1, s) + vec3{0, 0, s * .02f}, JP(b, 1, s) + vec3{0, 0, s * .02f}, .038f, .038f, 5, false);
      }
      // Footwell deck + non-slip rubber mats
      m.st = S(topC, M_CARPAINT, .30f);
      for (int i = 0; i < 6; i++) {
        float a = i / 6.f, b = (i + 1.f) / 6.f;
        vec3 pa = JP(a, 1, 1), pb = JP(b, 1, 1);
        m.quad({pa.x, pa.y, pa.z}, {pb.x, pb.y, pb.z}, {pb.x, pb.y, -pb.z}, {pa.x, pa.y, -pa.z});
      }
      m.st = S(0x202226, M_RUBBER, .88f);
      for (float s : {-1.f, 1.f}) m.bbox({L * .10f, gunY + .01f, s * .24f - .12f}, {L * .56f, gunY + .03f, s * .24f + .12f});
      // Rear boarding step mat
      m.bbox({L * .02f, gunY + .01f, -.32f}, {L * .14f, gunY + .035f, .32f});
      // Sculpted tapered front hood/cowl + accent deck
      m.st = S(accC, M_CARPAINT, .24f);
      m.roundBox({L * .64f, gunY + .16f, 0}, {L * .18f, .14f, B * .24f}, .09f);
      m.cyl({L * .72f, gunY + .16f, 0}, {L * .95f, gunY + .13f, 0}, B * .22f, .05f, 8);
      m.st = S(topC, M_CARPAINT, .24f);
      m.roundBox({L * .58f, gunY + .27f, 0}, {L * .13f, .13f, B * .19f}, .07f);
      // Tinted wind deflector & side mirrors
      m.st = S(0x16222a, M_PANE, .08f);
      m.quad({L * .68f, gunY + .36f, .18f}, {L * .56f, gunY + .50f, .15f}, {L * .56f, gunY + .50f, -.15f}, {L * .68f, gunY + .36f, -.18f});
      m.st = S(accC, M_CARPAINT, .28f);
      for (float s : {-1.f, 1.f}) m.roundBox({L * .62f, gunY + .38f, s * .24f}, {.06f, .04f, .05f}, .02f);
      // Stepped 2-person padded straddle saddle (rider hip height ~WATER_Y + 0.68 m)
      m.st = S(0x1c1e22, M_RUBBER, .82f);
      m.roundBox({L * .35f, gunY + .24f, 0}, {L * .20f, .12f, .19f}, .07f);
      m.st = S(accC, M_CLOTH, .75f);
      m.roundBox({L * .22f, gunY + .29f, 0}, {L * .09f, .09f, .17f}, .05f);
      // Rear passenger grab bar
      m.st = S(0x222428, M_METAL, .4f, 0, .6f);
      m.cyl({L * .12f, gunY + .28f, -.14f}, {L * .12f, gunY + .28f, .14f}, .018f, .018f, 5, false);
      // Steering column + swept handlebars + grips + gauge pod
      vec3 hb{L * .54f, gunY + .48f, 0};
      m.st = S(0x22252a, M_METAL, .35f, 0, .7f);
      m.cyl({L * .58f, gunY + .32f, 0}, hb, .035f, .028f, 6, false);
      m.roundBox(hb + vec3{.05f, -.01f, 0}, {.05f, .035f, .09f}, .02f);
      for (float s : {-1.f, 1.f}) {
        m.st = S(0xbec4ca, M_METAL, .22f, 0, .85f);
        m.cyl(hb, hb + vec3{-.06f, .02f, s * .25f}, .016f, .015f, 5, false);
        m.st = S(0x181a1d, M_RUBBER, .88f);
        m.cyl(hb + vec3{-.06f, .02f, s * .23f}, hb + vec3{-.09f, .02f, s * .34f}, .020f, .020f, 5, false);
      }
      // Side registration / name decal
      vec3 tc = rgb(botC);
      vec3 jTint = (tc.x * .299f + tc.y * .587f + tc.z * .114f) < .45f ? rgb(0xf4f0e4) : rgb(0x162436);
      float dz = B * .47f + .025f;
      decal(m, {L * .24f, gunY - .15f, dz}, {.88f, 0, 0}, {0, .13f, 0}, tSay[nameIdx], 0, jTint);
      decal(m, {L * .24f + .88f, gunY - .15f, -dz}, {-.88f, 0, 0}, {0, .13f, 0}, tSay[nameIdx], 0, jTint);
      hullSolid(p, yaw, L, B, gunY + .18f, SF_METAL);
      return;
    }

    if (kind == SB_RUNABOUT) {
      // ---- 2. SPORT RUNABOUT / SPEEDBOAT (~5.4 m long, ~2.15 m wide, open cockpit + wrap windshield + outboard) ----
      const float L = r.r(5.0f, 5.8f), B = L * r.r(.38f, .42f);
      const float gunY = WATER_Y + .68f, soleY = WATER_Y + .24f, sheer = .22f, full = .54f, stern = .82f;
      unsigned hullC = HULL_C[r.i(4)], stripeC = ACCENT_C[r.i(8)], seatC = r.chance(.5f) ? 0xe8e2d4 : 0xd4c8b2;

      if (!fine) {
        m.st = S(hullC, M_CARPAINT, .32f);
        m.quad({0, gunY, B * .42f}, {L * .58f, gunY, B * .5f}, {L, gunY + sheer, 0}, {L, gunY + sheer, 0});
        m.quad({L * .58f, gunY, -B * .5f}, {0, gunY, -B * .42f}, {L, gunY + sheer, 0}, {L, gunY + sheer, 0});
        m.st = S(0x1d2c36, M_PANE, .10f);
        m.box({L * .58f, gunY + .22f, 0}, {L * .08f, .20f, B * .38f}, 4);
        m.st = S(0x1c1e22, M_CARPAINT, .35f);
        m.box({-.18f, gunY + .25f, 0}, {.18f, .24f, .15f});
        return;
      }

      smallHull(m, L, B, gunY, soleY, .44f, .45f, sheer, full, stern, .64f, .14f, .15f, hullC, stripeC, 0x2e1a1a, 0xf2f0ea, 0xb49668, 10);

      // Padded aft sun-deck / engine hatch
      float wa = smallHullW(.07f, B, full, stern) - .18f;
      m.st = S(seatC, M_CLOTH, .72f);
      m.roundBox({L * .07f, gunY + .04f, 0}, {L * .06f, .05f, wa}, .03f);

      // Rear bench seat (port to starboard)
      float wr = smallHullW(.22f, B, full, stern) - .18f;
      m.st = S(seatC, M_CLOTH, .72f);
      m.roundBox({L * .22f, soleY + .24f, 0}, {.22f, .08f, wr}, .04f);
      m.roundBox({L * .16f, soleY + .44f, 0}, {.07f, .16f, wr}, .04f);
      m.st = S(stripeC, M_CLOTH, .75f);
      m.bbox({L * .15f, soleY + .48f, -wr * .85f}, {L * .21f, soleY + .55f, wr * .85f});

      // Twin front bucket seats (driver on starboard +z, passenger on port -z)
      for (float s : {-1.f, 1.f}) {
        float cz = s * (B * .21f);
        m.st = S(0xb8bec4, M_METAL, .28f, 0, .85f);
        m.cyl({L * .42f, soleY, cz}, {L * .42f, soleY + .24f, cz}, .045f, .045f, 6, false);
        m.st = S(seatC, M_CLOTH, .70f);
        m.roundBox({L * .42f, soleY + .28f, cz}, {.22f, .07f, .24f}, .04f);
        m.roundBox({L * .34f, soleY + .50f, cz}, {.07f, .20f, .23f}, .04f);
        m.st = S(stripeC, M_CLOTH, .74f);
        m.roundBox({L * .35f, soleY + .58f, cz}, {.06f, .07f, .19f}, .03f);
      }

      // Dashboard console (starboard helm + port glovebox)
      float wd = smallHullW(.60f, B, full, stern) - .16f;
      m.st = S(0xe8e5dc, M_PLAIN, .48f);
      m.bbox({L * .56f, soleY + .34f, -wd}, {L * .64f, gunY + .06f, wd});
      // Dark instrument panel & gauges on starboard
      m.st = S(0x1b1e24, M_PLAIN, .42f);
      m.bbox({L * .54f, gunY - .14f, .08f}, {L * .58f, gunY + .04f, wd - .05f});
      m.st = S(0xe8e4d4, M_GLOW, .3f, .22f);
      for (int g = 0; g < 3; g++) m.ball({L * .54f, gunY - .05f, .18f + g * .14f}, {.015f, .035f, .035f}, 5, 4);
      steeringHelm(m, {L * .51f, gunY - .02f, B * .21f}, .16f);

      // Swept wrap-around tinted windshield + aluminum frame
      float wwF = smallHullW(.66f, B, full, stern) - .13f, wwR = smallHullW(.50f, B, full, stern) - .14f;
      float yW0 = gunY + sheer * .42f, yW1 = yW0 + .40f;
      m.st = S(0x1b2c36, M_PANE, .08f);
      // Front glass
      m.quad({L * .66f, yW0, -wwF}, {L * .66f, yW0, wwF}, {L * .58f, yW1, wwF * .90f}, {L * .58f, yW1, -wwF * .90f});
      // Side wings
      for (float s : {-1.f, 1.f}) {
        vec3 a{L * .66f, yW0, s * wwF}, b{L * .58f, yW1, s * wwF * .90f}, c{L * .48f, yW0 + .16f, s * wwR}, d{L * .48f, yW0 - .02f, s * wwR};
        if (s > 0)
          m.quad(d, a, b, c);
        else
          m.quad(a, d, c, b);
      }
      // Aluminum windshield frame bars
      m.st = S(0xc8ced4, M_METAL, .20f, 0, .90f);
      m.cyl({L * .58f, yW1, -wwF * .90f}, {L * .58f, yW1, wwF * .90f}, .018f, .018f, 5, false);
      for (float s : {-1.f, 1.f}) {
        m.cyl({L * .66f, yW0, s * wwF}, {L * .58f, yW1, s * wwF * .90f}, .018f, .018f, 5, false);
        m.cyl({L * .58f, yW1, s * wwF * .90f}, {L * .48f, yW0 + .16f, s * wwR}, .016f, .016f, 5, false);
      }

      // Stainless bow grab rails
      for (float s : {-1.f, 1.f}) {
        float w1 = smallHullW(.70f, B, full, stern) - .10f, w2 = smallHullW(.92f, B, full, stern) - .06f;
        float y1 = gunY + sheer * .49f, y2 = gunY + sheer * .85f;
        m.cyl({L * .70f, y1 + .16f, s * w1}, {L * .92f, y2 + .18f, s * w2}, .014f, .014f, 5, false);
        m.cyl({L * .70f, y1, s * w1}, {L * .70f, y1 + .16f, s * w1}, .014f, .014f, 4, false);
        m.cyl({L * .92f, y2, s * w2}, {L * .92f, y2 + .18f, s * w2}, .014f, .014f, 4, false);
      }

      outboardMotor(m, gunY - .04f, r.chance(.5f) ? 0x1c1e22 : 0xeae8e0, stripeC, .95f);
      boatHardware(m, L, B, gunY, sheer, full, stern, true);
      boatNameDecals(m, L, B, gunY, sheer, full, stern, nameIdx, hullC, false);
      hullSolid(p, yaw, L, B, gunY, SF_METAL);
      return;
    }

    if (kind == SB_SKIFF) {
      // ---- 3. CENTER-CONSOLE UTILITY / FISHING MOTORBOAT (~5.6 m long, ~2.25 m wide, optional T-top canopy) ----
      const float L = r.r(5.2f, 6.0f), B = L * r.r(.39f, .43f);
      const float gunY = WATER_Y + .72f, soleY = WATER_Y + .26f, sheer = .26f, full = .58f, stern = .84f;
      unsigned hullC = HULL_C[r.i(8)], stripeC = ACCENT_C[r.i(8)], canopyC = CANVAS_C[r.i(5)];
      const bool hasTTop = r.chance(.52f);

      if (!fine) {
        m.st = S(hullC, M_CARPAINT, .34f);
        m.quad({0, gunY, B * .44f}, {L * .60f, gunY, B * .5f}, {L, gunY + sheer, 0}, {L, gunY + sheer, 0});
        m.quad({L * .60f, gunY, -B * .5f}, {0, gunY, -B * .44f}, {L, gunY + sheer, 0}, {L, gunY + sheer, 0});
        m.st = S(0xf0eee6, M_PLAIN, .45f);
        m.box({L * .48f, gunY + .38f, 0}, {.38f, .48f, .38f}, 4);
        if (hasTTop) {
          m.st = S(canopyC, M_CLOTH, .82f);
          m.box({L * .44f, soleY + 1.98f, 0}, {.90f, .06f, .78f});
        }
        return;
      }

      smallHull(m, L, B, gunY, soleY, .48f, .42f, sheer, full, stern, .74f, .08f, .16f, hullC, stripeC, 0x3a1c1a, 0xf2f0ea, 0xd8d6ce, 10);

      // Raised bow casting deck locker hatch
      m.st = S(0xe2dfd6, M_PLAIN, .55f);
      m.bbox({L * .77f, gunY + sheer * .58f, -.38f}, {L * .90f, gunY + sheer * .58f + .03f, .38f});

      // Center helm console
      const float cx = L * .49f, cyTop = soleY + 1.04f;
      m.st = S(0xf0eee6, M_CARPAINT, .36f);
      m.roundBox({cx, (soleY + cyTop) * .5f, 0}, {.36f, (cyTop - soleY) * .5f, .38f}, .06f);
      // Dark instrument dash + compass dome
      m.st = S(0x1c2026, M_PLAIN, .44f);
      m.bbox({cx - .37f, cyTop - .24f, -.30f}, {cx - .30f, cyTop - .04f, .30f});
      m.ball({cx + .05f, cyTop + .04f, 0}, {.055f, .045f, .055f}, 6, 4);
      steeringHelm(m, {cx - .40f, cyTop - .14f, -.08f}, .17f);

      // Plexiglass console windscreen + stainless grab rail hoop
      m.st = S(0x20343e, M_PANE, .08f);
      m.quad({cx + .26f, cyTop, -.33f}, {cx + .26f, cyTop, .33f}, {cx + .08f, cyTop + .36f, .30f}, {cx + .08f, cyTop + .36f, -.30f});
      m.st = S(0xc8ced4, M_METAL, .20f, 0, .90f);
      m.cyl({cx + .06f, cyTop + .42f, -.34f}, {cx + .06f, cyTop + .42f, .34f}, .018f, .018f, 5, false);
      for (float s : {-1.f, 1.f}) m.cyl({cx + .24f, cyTop - .02f, s * .36f}, {cx + .06f, cyTop + .42f, s * .34f}, .018f, .018f, 5, false);

      // Leaning-post helm bench seat behind console
      float hx = cx - .80f;
      m.st = S(0xc4cad0, M_METAL, .24f, 0, .88f);
      for (float s : {-1.f, 1.f}) {
        m.cyl({hx, soleY, s * .36f}, {hx, soleY + .68f, s * .36f}, .020f, .020f, 5, false);
        m.cyl({hx - .16f, soleY + .68f, s * .36f}, {hx - .18f, soleY + .96f, s * .36f}, .018f, .018f, 5, false);
      }
      m.st = S(0xf0ece2, M_CLOTH, .72f);
      m.roundBox({hx, soleY + .72f, 0}, {.18f, .07f, .42f}, .04f);
      m.roundBox({hx - .18f, soleY + .96f, 0}, {.06f, .08f, .40f}, .03f);

      // Forward marine cooler seat in front of console
      m.st = S(0xf4f4f0, M_PLAIN, .42f);
      m.roundBox({cx + .56f, soleY + .24f, 0}, {.19f, .22f, .36f}, .04f);
      m.st = S(stripeC, M_CLOTH, .74f);
      m.roundBox({cx + .56f, soleY + .48f, 0}, {.19f, .04f, .35f}, .02f);

      // Orange life ring mounted on starboard side of console
      lifeRing(m, {cx, soleY + .56f, .41f}, true, .20f);

      // Optional aluminum T-top with canvas shade canopy (~1.96 m standing headroom for 1.75 m player)
      if (hasTTop) {
        float tY = soleY + 1.96f;
        m.st = S(0xc6ccd2, M_METAL, .22f, 0, .90f);
        for (float s : {-1.f, 1.f}) {
          m.cyl({cx + .26f, soleY, s * .42f}, {cx + .26f, tY, s * .56f}, .024f, .022f, 5, false);
          m.cyl({cx - .32f, soleY, s * .42f}, {cx - .38f, tY, s * .56f}, .024f, .022f, 5, false);
          m.cyl({cx - .86f, tY, s * .72f}, {cx + .66f, tY, s * .72f}, .022f, .022f, 5, false);
        }
        m.st = S(canopyC, M_CLOTH, .82f);
        m.roundBox({cx - .10f, tY + .03f, 0}, {.82f, .035f, .74f}, .02f);
      }

      outboardMotor(m, gunY - .02f, r.chance(.5f) ? 0x20242a : 0xeae8e0, stripeC, 1.05f);
      boatHardware(m, L, B, gunY, sheer, full, stern, !hasTTop);
      boatNameDecals(m, L, B, gunY, sheer, full, stern, nameIdx, hullC, false);
      hullSolid(p, yaw, L, B, gunY, SF_METAL);
      return;
    }

    // ---- 4. COMPACT DAYSAILER / HARBOR SLOOP (~6.8 m long, ~2.45 m wide, recessed aft cockpit + tiller + mast) ----
    const float L = r.r(6.4f, 7.6f), B = L * r.r(.34f, .37f);
    const float gunY = WATER_Y + .76f, soleY = WATER_Y + .28f, sheer = .30f, full = .48f, stern = .74f;
    unsigned hullC = HULL_C[r.i(8)], stripeC = ACCENT_C[r.i(8)], sailC = CANVAS_C[r.i(5)];
    const float mastX = L * .56f, mastTop = gunY + L * 1.06f;

    if (!fine) {
      m.st = S(hullC, M_CARPAINT, .34f);
      m.quad({0, gunY, B * .38f}, {L * .55f, gunY, B * .5f}, {L, gunY + sheer, 0}, {L, gunY + sheer, 0});
      m.quad({L * .55f, gunY, -B * .5f}, {0, gunY, -B * .38f}, {L, gunY + sheer, 0}, {L, gunY + sheer, 0});
      m.st = S(0xf0eee6, M_PLAIN, .45f);
      m.box({L * .56f, gunY + .22f, 0}, {L * .18f, .24f, B * .28f}, 4);
      m.st = S(0xd4d8dc, M_METAL, .28f, 0, .82f);
      strip(m, {mastX, gunY, 0}, {mastX, mastTop, 0}, {0, 0, 1}, .07f);
      return;
    }

    smallHull(m, L, B, gunY, soleY, .56f, .62f, sheer, full, stern, .42f, .06f, .18f, hullC, stripeC, 0x3a1a18, 0xf2f0ea, 0xb49668, 10);

    // Aft cockpit slatted teak benches (port & starboard)
    for (float s : {-1.f, 1.f}) {
      float wb = smallHullW(.24f, B, full, stern) - .20f;
      m.st = S(0xb89664, M_WOOD, .76f);
      m.bbox({L * .08f, soleY + .32f, s > 0 ? wb - .36f : -wb}, {L * .41f, soleY + .37f, s > 0 ? wb : -wb + .36f});
    }
    // Rudder post + varnished wooden tiller arm at stern (ready for seated player to steer)
    m.st = S(0x8a562c, M_WOOD, .58f);
    m.cyl({L * .04f, soleY + .18f, 0}, {L * .04f, gunY + .08f, 0}, .038f, .034f, 6, false);
    m.cyl({L * .04f, gunY + .06f, 0}, {L * .24f, gunY + .10f, 0}, .026f, .020f, 6, false);

    // Low-profile cabin trunk + companionway hatch + side portholes + teak grab rails
    const float cabW = B * .28f, cabH = .44f;
    m.st = S(0xf2f0e8, M_CARPAINT, .36f);
    m.roundBox({L * .58f, gunY + cabH * .5f + .04f, 0}, {L * .19f, cabH * .5f, cabW}, .10f);
    // Companionway sliding hatch (dark wood trim)
    m.st = S(0x6e4424, M_WOOD, .68f);
    m.bbox({L * .39f, soleY + .30f, -.28f}, {L * .43f, gunY + cabH - .02f, .28f});
    // Side cabin portholes
    m.st = S(0x182630, M_PANE, .08f);
    for (float s : {-1.f, 1.f})
      for (float fx : {.51f, .64f})
        m.bbox({L * fx - .16f, gunY + .18f, s * (cabW + .005f) - .015f}, {L * fx + .16f, gunY + .34f, s * (cabW + .005f) + .015f});
    // Teak cabin roof grab rails
    m.st = S(0x9a6838, M_WOOD, .66f);
    for (float s : {-1.f, 1.f}) m.cyl({L * .46f, gunY + cabH + .08f, s * (cabW - .10f)}, {L * .70f, gunY + cabH + .08f, s * (cabW - .10f)}, .018f, .018f, 5, false);

    // Aluminum mast, spreaders, boom, furled canvas mainsail, and standing rigging
    m.st = S(0xd4d8dc, M_METAL, .26f, 0, .85f);
    m.cyl({mastX, gunY + cabH, 0}, {mastX, mastTop, 0}, .055f, .036f, 7, false);
    float spY = lerp(gunY + cabH, mastTop, .54f);
    m.cyl({mastX, spY, -B * .32f}, {mastX, spY, B * .32f}, .018f, .018f, 5, false);
    // Boom + furled mainsail cover
    const float boomY = gunY + cabH + .62f;
    m.cyl({mastX, boomY, 0}, {L * .14f, boomY + .06f, 0}, .042f, .038f, 6, false);
    m.st = S(sailC, M_CLOTH, .82f);
    m.cyl({mastX - .06f, boomY + .09f, 0}, {L * .16f, boomY + .13f, 0}, .11f, .085f, 7);
    // Standing rigging: forestay, backstay, port & starboard shrouds
    vec3 mTopW = xform(m.X, {mastX, mastTop - .08f, 0});
    wire({mTopW, xform(m.X, {L * .96f, gunY + sheer, 0})}, .011f, 0xa2a8ac);
    wire({mTopW, xform(m.X, {L * .02f, gunY + .04f, 0})}, .010f, 0xa2a8ac);
    for (float s : {-1.f, 1.f}) {
      float wSh = smallHullW(.54f, B, full, stern) - .08f;
      wire({mTopW, xform(m.X, {mastX, spY, s * B * .31f}), xform(m.X, {L * .54f, gunY + sheer * .29f, s * wSh})}, .010f, 0xa2a8ac);
    }

    // Stainless bow pulpit rail + stern pushpit + orange life ring
    m.st = S(0xc8ced4, M_METAL, .20f, 0, .90f);
    for (float s : {-1.f, 1.f}) {
      float w1 = smallHullW(.82f, B, full, stern) - .08f;
      float y1 = gunY + sheer * .67f, yBow = gunY + sheer;
      m.cyl({L * .82f, y1, s * w1}, {L * .82f, y1 + .36f, s * w1}, .015f, .015f, 4, false);
      m.cyl({L * .82f, y1 + .36f, s * w1}, {L * .97f, yBow + .40f, 0}, .015f, .015f, 4, false);
    }
    lifeRing(m, {L * .04f, gunY + .24f, smallHullW(.04f, B, full, stern) - .26f}, false, .21f);

    boatHardware(m, L, B, gunY, sheer, full, stern, false);
    boatNameDecals(m, L, B, gunY, sheer, full, stern, nameIdx, hullC, true);
    hullSolid(p, yaw, L, B, gunY, SF_METAL);
  }

  void sailBoat(vec3 p, float yaw, float /*L*/, int seed, bool fine) { smallBoat(p, yaw, -1, seed, fine); }
  void crane(vec3 p, float H, float reach, bool fine) {  // ship-to-shore gantry; its boom points along +x
    MB m = mb();
    m.st = S(0xd8641c, M_METAL, .55f);
    for (float x : {-9.f, 9.f})
      for (float z : {-7.f, 7.f}) {
        m.bbox({p.x + x - .6f, p.y, p.z + z - .6f}, {p.x + x + .6f, p.y + H, p.z + z + .6f}, 4);
        if (fine) solidBox({p.x + x - .8f, p.y, p.z + z - .8f}, {p.x + x + .8f, p.y + H, p.z + z + .8f}, SF_METAL);
      }
    for (float x : {-9.f, 9.f}) {
      strut(m, {p.x + x, p.y + 5, p.z - 7}, {p.x + x, p.y + 5, p.z + 7}, .8f, 1);
      strut(m, {p.x + x, p.y + H, p.z - 7}, {p.x + x, p.y + H, p.z + 7}, .9f, 1.2f);
      strut(m, {p.x + x, p.y + 5, p.z - 7}, {p.x + x, p.y + H, p.z + 7}, .4f, .4f);
    }
    for (float z : {-7.f, 7.f}) {
      strut(m, {p.x - 9, p.y + H * .55f, p.z + z}, {p.x + 9, p.y + H * .55f, p.z + z}, .8f, 1);
      strut(m, {p.x - 9, p.y + H * .55f, p.z + z}, {p.x + 9, p.y + H, p.z + z}, .4f, .4f);
    }
    for (float z : {-2.4f, 2.4f}) {
      strut(m, {p.x - 22, p.y + H + .8f, p.z + z}, {p.x + reach, p.y + H + .8f, p.z + z}, .6f, 1.6f, true);
      strut(m, {p.x + 4, p.y + H + 14, p.z + z * .4f}, {p.x + reach * .92f, p.y + H + 1.6f, p.z + z}, .14f, .14f);
      strut(m, {p.x + 4, p.y + H + 14, p.z + z * .4f}, {p.x - 20, p.y + H + 1.6f, p.z + z}, .14f, .14f);
      strut(m, {p.x + 9, p.y + H, p.z + z}, {p.x + 4, p.y + H + 14, p.z + z * .4f}, .6f, .6f);
      strut(m, {p.x - 9, p.y + H, p.z + z}, {p.x + 4, p.y + H + 14, p.z + z * .4f}, .5f, .5f);
    }
    if (fine)
      for (float x = -20; x < reach; x += 5) strut(m, {p.x + x, p.y + H + .8f, p.z - 2.4f}, {p.x + x, p.y + H + .8f, p.z + 2.4f}, .3f, .5f);
    m.st = S(0xf0ece2, M_PLAIN, .5f);
    m.bbox({p.x - 20, p.y + H + 1.6f, p.z - 2.6f}, {p.x - 12, p.y + H + 5, p.z + 2.6f}, 4);
    m.st = S(0x24343a, M_METAL, .15f, 0, .8f);
    m.box({p.x + 14, p.y + H - 1.6f, p.z}, {1.2f, 1.1f, 1.2f});
    m.st = S(0x1c1e20, M_METAL);
    for (float z : {-1.f, 1.f}) m.cyl({p.x + 18, p.y + 9, p.z + z}, {p.x + 18, p.y + H, p.z + z}, .04f, .04f, 4, false);
    m.st = S(0xd8b01c, M_METAL, .5f);
    m.box({p.x + 18, p.y + 8.8f, p.z}, {1.2f, .2f, 5.6f});
  }
  // Export terminal on the landfill. A painted square with a sign marks where cars for shipping are left (NJ_YARD).
  void yard(const Rect &t, bool fine) {
    const float Y = NJ_LOW;
    auto in = [&](float x, float z) { return t.has(std::min(x, -1261.f), z); };
    const Rect f{NJ_SHORE, YARD_X, YARD_Z0, YARD_Z1};
    float z0 = std::max(t.z0, f.z0), z1 = std::min(t.z1, f.z1);
    if (z1 <= z0) return;
    MB m = mb();
    m.st = S(0x5c5c5e, M_ASPHALT, .95f);
    m.quad({f.x0, Y, z1}, {f.x1, Y, z1}, {f.x1, Y, z0}, {f.x0, Y, z0});
    m.st = S(0x6b6154, M_STONE, .95f, 0, .6f);
    m.quad({f.x1, RIVERBED, z1}, {f.x1, RIVERBED, z0}, {f.x1, Y, z0}, {f.x1, Y, z1});
    if (z0 == f.z0) m.quad({f.x1, RIVERBED, z0}, {f.x0, RIVERBED, z0}, {f.x0, Y, z0}, {f.x1, Y, z0});
    if (z1 == f.z1) m.quad({f.x0, RIVERBED, z1}, {f.x1, RIVERBED, z1}, {f.x1, Y, z1}, {f.x0, Y, z1});
    if (fine) {
      solidBox({f.x1 - 1.2f, RIVERBED, z0}, {f.x1, Y, z1}, SF_CONCRETE);
      if (z0 == f.z0) {
        solidBox({f.x0, RIVERBED, z0}, {f.x1, Y, z0 + 1.2f}, SF_CONCRETE);
        ladder({f.x0 + 30, WATER_Y, z0}, -PI / 2, Y - WATER_Y);
      }
      if (z1 == f.z1) {
        solidBox({f.x0, RIVERBED, z1 - 1.2f}, {f.x1, Y, z1}, SF_CONCRETE);
        ladder({f.x0 + 30, WATER_Y, z1}, PI / 2, Y - WATER_Y);
      }
      for (float z = f.z0 + 10; z < f.z1; z += 26)
        if (z >= z0 && z < z1) {
          m.st = S(0x2c2e30, M_METAL, .6f);
          m.cyl({f.x1 - .8f, Y, z}, {f.x1 - .8f, Y + .5f, z}, .2f, .16f, 10);
          m.st = S(0x161718, M_RUBBER, .9f);
          m.cyl({f.x1 + .35f, WATER_Y + .4f, z + 6}, {f.x1 + .35f, WATER_Y + 3.4f, z + 6}, .45f, .45f, 12);
        }
      street_(t, {RIVER_RD + NJ_HW, Y + .006f, 560}, {-1160, Y + .006f, 560}, NJ_HW, {RIVER_RD}, true);
    }
    // stacks of boxes: rows along x, blocks separated by lanes for the trucks
    static const unsigned cc[] = {0x8a2c22, 0x1f4a7a, 0x2a6a4a, 0xc8761c, 0x6a6e72, 0x7a2a4a, 0xd0b03a, 0x2a7a8a, 0xb8b4a8};
    for (int b = 0; b < 4; b++) {
      float bz = b < 2 ? 482 + b * 29.f : 640 + (b - 2) * 27.f;
      for (int i = 0; i < 5; i++)
        for (int j = 0; j < 7; j++) {
          Rng r(b * 1000 + i * 50 + j);
          float x = -1262 + i * 13.1f + (b & 1) * 4, z = bz + j * 2.62f;
          int h = r.i(5);
          if (b == 3 && i > 2) h = std::max(0, 3 - j / 2);
          if (!in(-1230, z) || !h) continue;
          for (int k = 0; k < h; k++) {
            unsigned c = cc[r.i(9)];
            int tag = r.i(12);
            if (fine)
              container(m, {x, Y + k * 2.61f, z}, true, c, tag);
            else if (k == h - 1) {
              m.st = S(c, M_CORRUGATE, .7f);
              m.bbox({x, Y, z}, {x + 12.2f, Y + h * 2.61f, z + 2.44f}, 4);
            }
          }
          if (fine) solidBox({x, Y, z}, {x + 12.2f, Y + h * 2.61f, z + 2.44f}, SF_METAL);
          if (fine && h < 3) rail({{x, Y + h * 2.61f + .01f, z + 2.44f}, {x + 12.2f, Y + h * 2.61f + .01f, z + 2.44f}}, SF_METAL, "Container");
        }
    }
    // the ship and its cranes
    if (in(-1240, 600)) {
      vec3 p{-1134, 0, 716};
      {
        MB q = mb();
        q.X = mAt(p, -PI / 2);
        hull(q, 246, 27, 6, 12, S(0x7a1f1c, M_CARPAINT, .5f), 0x3a4a3a, fine ? 26 : 12, .74f, 1.4f, .92f);
        q.st = S(0x6a4a3c, M_PLAIN, .8f);
        deckTop(q, 246, 27, 6, .74f, .92f, 1.4f, fine ? 16 : 8);
        q.st = S(0xf0ece2, M_PLAIN, .5f);
        q.bbox({12, 6, -12}, {28, 27, 12}, 4);
        q.bbox({14, 27, -14.5f}, {24, 30, 14.5f}, 4);
        q.st = S(0x24343a, M_METAL, .12f, 0, .85f);
        q.bbox({13.9f, 28.2f, -14.6f}, {24.1f, 29.4f, 14.6f}, 12);
        q.st = S(0x7a1f1c, M_CARPAINT, .5f);
        q.bbox({6, 6, -4}, {12, 31, 4}, 4);
        decal(q, {70, 1.6f, -13.6f}, {-1, 0, 0}, {0, .1f, 0}, tSay[32]);
        for (int s = 0; s < 2; s++) decal(q, {s ? 150.f : 70, .4f, s ? -13.62f : 13.62f}, {s ? -80.f : 80, 0, 0}, {0, 4.6f, 0}, tSay[32]);
        Rng r(77);
        for (int i = 0; i < 13; i++)
          for (int j = 0; j < 9; j++) {
            int h = 1 + r.i(5);
            for (int k = 0; k < h; k++) {
              unsigned c = cc[r.i(9)];
              vec3 lo{36 + i * 13.f, 6.6f + k * 2.61f, -11.4f + j * 2.54f};
              if (fine)
                container(q, lo, true, c, -1);
              else if (k == h - 1 || ((j == 0 || j == 8) && i % 3 == 0)) {
                q.st = S(c, M_CORRUGATE, .7f);
                q.bbox({lo.x, k == h - 1 && j > 0 && j < 8 ? 6.f : lo.y, lo.z}, lo + vec3{12.2f, 2.6f, 2.44f}, k == h - 1 ? 4 : 12);
              }
            }
          }
      }
      if (fine) {
        hullSolid(p, -PI / 2, 246, 27, 6.6f);
        solidBox({-1146, 6, 516}, {-1122, 11.5f, 680}, SF_METAL);
        solidBox({-1146, 6, 686}, {-1122, 30, 706}, SF_METAL);
      }
    }
    for (float z : {516.f, 640.f})
      if (in(-1240, z)) crane({YARD_X - 12, Y, z}, 34, 44, fine);
    // Upgraded Export Terminal industrial/maritime features (clear of NJ_YARD, Lorraine's board, vig_night_shift & jumps!)
    if (in(-1278, 560)) indWeighGate({-1278, Y, 560}, 0, fine, &tIndPortGate);
    if (in(-1283, 492)) indDriveThruWarehouse({-1283, Y, 492}, 18, 52, 8.2f, false, 0x5c6870, fine, &tIndPortGate);
    if (in(-1268, 474)) indRailSpur({-1268, Y, 408}, {-1268, Y, 540}, fine, 2, 55);
    if (in(-1206, 505)) indYardCrane({-1206, Y, 505.5f}, 12.f, 12.5f, true, 0xd8761c, fine);
    if (in(-1158, 476)) {
      // Harbor Master watchhouse + green pierhead navigation beacon on NE quay corner
      blk({-1166, Y, 473}, {-1157, Y + 5.6f, 480}, S(0x8c4434, M_BRICK, .9f), fine, SF_BRICK);
      panes({-1157, Y, 480}, {0, 0, -1}, {1, 0, 0}, 7, 3, 1, 1.5f, 1.4f, 3.0f, 3.0f, 845);
      indHarborBeacon({-1153.5f, Y, 473.5f}, false, fine);
    }
    for (vec2 lm : {vec2{-1262, 476}, vec2{-1156, 476}, vec2{-1262, 694}, vec2{-1156, 694}})
      if (in(lm.x, lm.y)) indHighMastLight({lm.x, Y, lm.y}, 16.f, fine);
    vec3 q = NJ_YARD;
    if (!in(q.x, q.z)) return;
    m.st = S(0xf2c21a, M_PAINT, .7f);
    for (float s : {-1.f, 1.f}) {
      m.quad({q.x - 5, Y + .02f, q.z + s * 3.6f + .12f}, {q.x + 5, Y + .02f, q.z + s * 3.6f + .12f}, {q.x + 5, Y + .02f, q.z + s * 3.6f - .12f},
             {q.x - 5, Y + .02f, q.z + s * 3.6f - .12f});
      m.quad({q.x + s * 5 - .12f, Y + .02f, q.z + 3.6f}, {q.x + s * 5 + .12f, Y + .02f, q.z + 3.6f}, {q.x + s * 5 + .12f, Y + .02f, q.z - 3.6f},
             {q.x + s * 5 - .12f, Y + .02f, q.z - 3.6f});
    }
    container(m, {q.x + 7, Y, q.z - 9}, false, 0x24303a, -1);
    for (float s : {-1.f, 1.f}) {
      m.st = S(0x24303a, M_CORRUGATE, .7f);
      plate(m, {q.x + 7 + (s > 0 ? 2.44f : 0), Y + 2.6f, q.z + 3.2f}, {q.x + 7 + (s > 0 ? 2.44f : 0), Y + .1f, q.z + 3.2f},
            {q.x + 7 + (s > 0 ? 3.4f : -1), Y + .1f, q.z + 4.1f}, {q.x + 7 + (s > 0 ? 3.4f : -1), Y + 2.6f, q.z + 4.1f}, .06f);
    }
    blk({q.x - 22, Y, q.z - 14}, {q.x - 12, Y + 3, q.z - 10.5f}, S(0xd8d0b8, M_CORRUGATE, .7f), fine);
    panes({q.x - 22, Y, q.z - 10.5f}, {1, 0, 0}, {0, 0, 1}, 10, 3, 1, 1.8f, 1.2f, 1, 3, 811);
    sign({q.x - 21, Y + 3.05f, q.z - 10.45f}, {8, 0, 0}, {0, 1.3f, 0}, tTown[23], .3f);
    if (!fine) return;
    solidBox({q.x + 7, Y, q.z - 9}, {q.x + 9.44f, Y + 2.6f, q.z + 3.2f}, SF_METAL);
    for (float x : {-1255.f, -1215.f, -1172.f}) prop(PR_LAMP, {x, Y, 572}, -PI / 2);
    {
      vec3 a{-1254, Y, 628}, b{-1242, Y + 3.2f, 628};
      m.st = S(0xb8a030, M_METAL, .6f);
      Way w({a, b});
      ribbon(w, 0, 1, -2.4f, 2.4f, .02f, S(0x8a8478, M_METAL, .7f));
      m.st = S(0xb8a030, M_METAL, .6f);
      for (float s : {-2.4f, 2.4f}) strut(m, a + vec3{0, -.1f, s}, b + vec3{0, -.25f, s}, .2f, .5f, true);
      strut(m, {b.x - .3f, Y, b.z - 2}, {b.x - .3f, b.y, b.z - 2}, .3f, .3f);
      strut(m, {b.x - .3f, Y, b.z + 2}, {b.x - .3f, b.y, b.z + 2}, .3f, .3f);
      slope(a, b, 2.4f, .1f, .02f, SF_METAL);
    }  // loading ramp left pointing at the river
  }
  void lowBank(const Rect &t, bool fine) {
    if (t.x1 < -1300) return;
    const float Y = NJ_LOW;
    MB m = mb();
    yard(t, fine);
    auto on = [&](float z) { return z >= t.z0 && z < t.z1; };
    const Finish wd = S(0x7a6a56, M_WOOD, .9f, 0, .5f);
    auto jetty = [&](float x0, float x1, float a, float b, Finish top, float y) {
      m.st = top;
      m.quad({x0, y, b}, {x1, y, b}, {x1, y, a}, {x0, y, a});
      m.st = S(0x4a3c30, M_WOOD, .9f, 0, .6f);
      m.bbox({x0, y - .5f, a}, {x1, y - .001f, b}, 12);
      if (fine) {
        solidBox({x0, RIVERBED, a}, {x1, y, b}, SF_WOOD);
        for (float x = x0 + 2; x < x1; x += 5)
          for (float z : {a + .2f, b - .2f}) m.cyl({x, RIVERBED + 4, z}, {x, y - .4f, z}, .18f, .18f, 6, false);
        ladder({x1 - 4, WATER_Y, b}, PI / 2, y - WATER_Y);
      }
    };
    if (on(-930)) {
      stumps(-1266, -1196, -952, -910, 301, fine);
      m.st = S(0x5a3a2c, M_METAL, .8f);
      for (float z : {-944.f, -918.f})
        for (float x : {-1258.f, -1246.f}) {
          m.bbox({x - .3f, RIVERBED, z - .3f}, {x + .3f, 15, z + .3f});
          if (fine) solidBox({x - .3f, RIVERBED, z - .3f}, {x + .3f, 15, z + .3f}, SF_METAL);
        }
      for (float x : {-1258.f, -1246.f}) {
        strut(m, {x, 14.5f, -944}, {x, 14.5f, -918}, .5f, 1.2f);
        strut(m, {x, 7, -944}, {x, 14, -918}, .25f, .25f);
        strut(m, {x, 14, -944}, {x, 7, -918}, .25f, .25f);
      }
      jetty(NJ_SHORE, -1210, -884, -872, wd, Y);
    }
    if (on(-880) && fine) {
      m.st = S(0x5a4030, M_METAL, .8f);
      for (float x = -1286; x < -1274; x += 6) {
        m.box({x, Y + .08f, -905}, {.06f, .07f, 50});
        m.box({x + 1.44f, Y + .08f, -905}, {.06f, .07f, 50});
      }
      m.st = S(0x4a3a2c, M_WOOD, .95f);
      for (float z = -954; z < -856; z += 1.2f)
        for (float x : {-1285.3f, -1279.3f}) m.box({x, Y + .02f, z}, {1.3f, .05f, .12f});
      boxcar({-1285.3f, Y, -930}, 0x7a3a24, 34);
      boxcar({-1285.3f, Y, -912}, 0x2a4a6a, 36);
      boxcar({-1279.3f, Y, -890}, 0x6a5a34, 32);
    }
    if (on(-640)) {
      shed(-1289, -1273, -694, -590, Y, 12, 0x8a5a44, 0x4a4540, fine, true);
      docks({-1289, Y, -692}, {0, 0, 1}, {-1, 0, 0}, 100, 9, 5, 4.4f, fine ? 4 : -1);
      sign({-1272.9f, Y + 7.6f, -600}, {0, 0, -84}, {0, 3.6f, 0}, tTown[24], .15f);
      jetty(NJ_SHORE, -1222, -650, -636, wd, Y);
    }
    if (on(-400)) {  // marina — floating docks lowered to player boarding height with varied small watercraft
      const float dockY = -1.25f;
      jetty(NJ_SHORE, -1186, -452, -446, wd, dockY);
      jetty(NJ_SHORE, -1186, -402, -396, wd, dockY);
      jetty(NJ_SHORE, -1186, -352, -346, wd, dockY);
      if (fine)
        for (float z : {-449.f, -399.f, -349.f}) {
          slope({NJ_SHORE - 7, Y, z}, {NJ_SHORE + .2f, dockY, z}, 2.4f, .5f, .02f, SF_WOOD);
          slope({NJ_SHORE + 6, dockY, z}, {NJ_SHORE - 1, Y, z}, 2, .3f, .02f, SF_WOOD);
          m.st = wd;
          m.quad({NJ_SHORE + 6, dockY + .02f, z + 2}, {NJ_SHORE + 6, dockY + .02f, z - 2}, {NJ_SHORE - 1, Y + .02f, z - 2}, {NJ_SHORE - 1, Y + .02f, z + 2});
          // Mooring posts along the dock edges
          m.st = S(0x4a3c30, M_WOOD, .9f);
          for (int i = 0; i < 11; i++)
            for (float s : {-1.f, 1.f})
              m.cyl({-1258 + i * 6.4f + 2.8f, dockY, z + s * 2.82f}, {-1258 + i * 6.4f + 2.8f, dockY + .72f, z + s * 2.82f}, .11f, .10f, 6, false);
        }
      // All marina slips are populated with live player-usable watercraft by WaterTraffic (marinas.inl).
      blk({-1290, Y, -372}, {-1276, Y + 6, -330}, S(0x8fa4b0, M_PLAIN, .8f), fine, SF_WOOD);
      {
        MB q = mb();
        roof2(q, -1290, -1276, -372, -330, Y + 6, 3.2f, false, .8f, S(0x4a4644, M_ROOF, .95f));
      }
      panes({-1276, Y, -330}, {0, 0, -1}, {1, 0, 0}, 42, 10, 2, 2.4f, 1.5f, .9f, 2.8f, 820, fine ? 0xf4f2ea : 0);
      panes({-1290, Y, -372}, {0, 0, 1}, {-1, 0, 0}, 42, 10, 2, 2.0f, 1.5f, .9f, 2.8f, 822, fine ? 0xf4f2ea : 0);
      sign({-1290.1f, Y + 4.6f, -362}, {0, 0, 22}, {0, 1.3f, 0}, tTown[25], .3f);
    }
    if (on(-165)) {  // the coffee works, with a cup that steams in neon toward Manhattan
      blk({-1290, Y, -232}, {-1273, Y + 24, -98}, S(0xb8a078, M_FACADE, .9f, 0, 6 / 8.f), fine);
      m.st = S(0xb8a078, M_BRICK, .9f, 0, .6f);
      m.bbox({-1290.3f, Y + 23.4f, -232.3f}, {-1272.7f, Y + 24.6f, -97.7f});
      panes({-1273, Y, -98}, {0, 0, -1}, {1, 0, 0}, 134, 26, 6, 3.6f, 2.4f, 1.2f, 3.8f, 830);
      panes({-1290, Y, -232}, {0, 0, 1}, {-1, 0, 0}, 134, 26, 6, 3.6f, 2.4f, 1.2f, 3.8f, 834);
      m.st = S(0x9a8462, M_BRICK, .9f, 0, .6f);
      m.cyl({-1282, Y + 24, -112}, {-1282, Y + 52, -112}, 2.4f, 1.8f, fine ? 20 : 8);
      if (fine) solid(SOL_CYL, {-1282, 0, -112}, {2.4f, 0, 2.4f}, 0, Y + 20, Y + 52, Y + 52, SF_BRICK);
      m.st = S(0x2a2c30, M_METAL, .5f);
      for (float z = -224; z < -128; z += 8) {
        m.cyl({-1275, Y + 24.6f, z}, {-1275, Y + 40, z}, .14f, .14f, 5, false);
        m.cyl({-1284, Y + 24.6f, z}, {-1275, Y + 36, z}, .09f, .09f, 4, false);
      }
      for (float h : {27.f, 33.f, 40.f}) m.cyl({-1275, Y + h, -224}, {-1275, Y + h, -128}, .1f, .1f, 5, false);
      sign({-1274.7f, Y + 27, -150}, {0, 0, -74}, {0, 10.5f, 0}, tTown[26], .9f);
      sign({-1274.7f, Y + 26, -128}, {0, 0, -19}, {0, 19, 0}, tTown[27], .9f);
      jetty(NJ_SHORE, -1236, -190, -170, S(0x8c867a, M_SIDEWALK, .9f), Y);
      if (fine) {
        docks({-1290, Y, -228}, {0, 0, 1}, {-1, 0, 0}, 60, 6, 5, 4.4f, 1);
        m.st = S(0x5a4632, M_CLOTH, .9f);
        for (int i = 0; i < 9; i++) m.roundBox({-1250 + (i % 3) * 1.3f, Y + .4f + (i / 6) * .7f, -186.f + (i % 2) * 1.1f}, {.6f, .36f, .5f}, .2f);
      }
    }
    if (on(110)) {
      m.st = S(0xc8b48c, M_ROOF, .95f);
      m.quad({RIVER_RD + NJ_HW + 2.6f, Y + .01f, 190}, {NJ_SHORE, Y + .01f, 190}, {NJ_SHORE, Y + .01f, 30}, {RIVER_RD + NJ_HW + 2.6f, Y + .01f, 30});
      m.st = S(0x6a4438, M_METAL, .8f);
      m.bbox({-1258, WATER_Y - 1, 70}, {-1212, .8f, 142}, 4);
      m.st = S(0x9a7448, M_ROOF, .95f);
      m.quad({-1257.5f, .82f, 122}, {-1212.4f, .82f, 122}, {-1212.4f, .82f, 90}, {-1257.5f, .82f, 90});
      m.quad({-1224, .82f, 118}, {-1212.4f, 3.4f, 116}, {-1212.4f, 3.4f, 96}, {-1224, .82f, 94});
      m.quad({-1212.4f, .8f, 118}, {-1212.4f, .8f, 94}, {-1212.4f, 3.4f, 96}, {-1212.4f, 3.4f, 116});
      m.quad({-1224, .82f, 118}, {-1212.4f, .8f, 118}, {-1212.4f, 3.4f, 116}, {-1212.4f, 3.4f, 116});
      m.quad({-1212.4f, .8f, 94}, {-1224, .82f, 94}, {-1212.4f, 3.4f, 96}, {-1212.4f, 3.4f, 96});
      if (fine) {
        solidBox({-1258, RIVERBED, 70}, {-1212, .8f, 142}, SF_METAL);
        solidBox({-1257.5f, .5f, 90}, {-1212.4f, .82f, 122}, SF_DIRT);
        solid(SOL_WEDGE, {-1218.2f, 0, 106}, {5.8f, 0, 11}, 0, .5f, .82f, 3.4f, SF_DIRT);
        ladder({-1212, WATER_Y, 84}, 0, .8f - WATER_Y);
        ladder({-1230, WATER_Y, 142}, PI / 2, .8f - WATER_Y);
        ladder({-1230, WATER_Y, 70}, -PI / 2, .8f - WATER_Y);
      }
      m.st = S(0x8a7058, M_ROOF, .95f);
      for (float z : {82.f, 129.f}) {
        m.cyl({-1247, .8f, z}, {-1247, 6.2f, z}, 7.5f, .4f, fine ? 22 : 8);
        if (fine)
          for (int k = 0; k < 6; k++) {
            float q = k * PI / 3;
            solid(SOL_WEDGE, vec3{-1247, 0, z} - yawDir(q) * 3.6f, {3.6f, 0, 2.2f}, q, .5f, .8f, 6.0f, SF_DIRT);
          }
      }
      vec3 a{-1283.6f, Y, 106}, b{-1270.6f, Y + 3.0f, 106};
      Way w({a, b});
      ribbon(w, 0, 1, -3.4f, 3.4f, .02f, S(0x9a7448, M_ROOF, .95f));
      m.st = S(0x9a7448, M_ROOF, .95f);
      for (float s : {-1.f, 1.f}) m.quad({a.x, Y, a.z + s * 3.4f}, {b.x, Y, b.z + s * 5.4f}, {b.x, b.y, b.z + s * 3.4f}, {a.x, a.y, a.z + s * 3.4f});
      m.quad({b.x, Y, b.z + 5.4f}, {b.x, Y, b.z - 5.4f}, {b.x, b.y, b.z - 3.4f}, {b.x, b.y, b.z + 3.4f});
      if (fine) {
        slope(a, b, 3.4f, .4f, .02f, SF_DIRT);
      }
    }  // dirt barge and a jump onto it
    if (on(330)) {
      shed(-1290, -1274, 270, 400, Y, 9, 0x7a7466, 0x504a44, fine, true);
      stumps(-1266, -1206, 300, 344, 330, fine);
      if (fine) docks({-1290, Y, 274}, {0, 0, 1}, {-1, 0, 0}, 120, 10, 5, 4.6f, 0);
      say(35, {-1273.9f, Y + 5.4f, 360}, {0, 0, -26}, 3);
    }
    // Harbor Tug Basin (z = 700..770 open water for EXPORT QUALITY stunt jump) + "Portside DIY" Waterfront Skate Plaza + South Port Oil Refinery Wharf
    if (on(734)) {
      // Portside DIY Waterfront Skate Plaza (x = -1288..-1254, z = 712..756, concrete pier deck overlooking Harbor Tug Basin, 70 m west of EXPORT QUALITY)
      MB sm = mb();
      sm.st = S(0xb2aa9c, M_SIDEWALK, .9f);
      sm.quad({-1288, Y + .025f, 756}, {-1254, Y + .025f, 756}, {-1254, Y + .025f, 712}, {-1288, Y + .025f, 712});
      // Solid concrete pier substructure & timber pilings supporting the over-water deck (x = NJ_SHORE..-1254)
      sm.st = S(0x6b6154, M_STONE, .95f, 0, .6f);
      sm.bbox({NJ_SHORE, RIVERBED, 712}, {-1254, Y + .02f, 756}, 4);
      if (fine) {
        solidBox({NJ_SHORE, RIVERBED, 712}, {-1254, Y + .025f, 756}, SF_CONCRETE);
        sm.st = S(0x4a3c30, M_WOOD, .92f);
        for (float pz = 714.f; pz <= 754.f; pz += 5.f) sm.cyl({-1253.8f, WATER_Y - 1.5f, pz}, {-1253.8f, Y + .22f, pz}, .22f, .20f, 6, false);
        for (float px = NJ_SHORE + 2.f; px < -1254.f; px += 4.f) {
          sm.cyl({px, WATER_Y - 1.5f, 711.8f}, {px, Y + .22f, 711.8f}, .22f, .20f, 6, false);
          sm.cyl({px, WATER_Y - 1.5f, 756.2f}, {px, Y + .22f, 756.2f}, .22f, .20f, 6, false);
        }
        pipeRail({-1254.5f, Y + 1.02f, 713.5f}, {-1254.5f, Y + 1.02f, 754.5f}, .045f, S(0x3a464e, M_METAL, .45f), "Tug Basin Rail", 3.5f);
        ladder({-1253.8f, WATER_Y, 734.f}, 0, Y - WATER_Y);
      }
      extGrindLedge({-1282, Y, 716}, {-1260, Y + .54f, 718}, 0x7c7872, 0xd8a224, "Tug Basin Ledge", fine);
      extGrindLedge({-1282, Y, 750}, {-1260, Y + .46f, 752}, 0x7c7872, 0x2c5674, "Portside Bench", fine);
      if (fine) {
        quarter(-1283.f, 734.f, 0.f, 1.55f, 12.f, 2.2f, 1.4f, "Portside Quarter", Y);
        kicker(-1271.f, 730.f, -PI / 2, 2.0f, 3.0f, .95f, Y);
        kicker(-1271.f, 738.f, PI / 2, 2.0f, 3.0f, .95f, Y);
        pipeRail({-1274, Y + .48f, 722}, {-1260, Y + .48f, 722}, .044f, S(0x285680, M_METAL, .4f), "Harbor Flatbar", 3.5f, true);
        pipeRail({-1274, Y + .48f, 744}, {-1260, Y + .48f, 744}, .044f, S(0xe2a822, M_METAL, .4f), "Dock Rail", 3.5f, true);
        indHighMastLight({-1286, Y, 754}, 13.f, true);
      }
      // Moored harbor work barge tucked in the Tug Basin right beside Portside DIY (60 m west of EXPORT QUALITY jump path)
      indCoastalTanker({-1244, 0, 720}, PI * .5f, 34.f, 9.5f, fine, false);
    }
    if (t.z1 > OIL_Z0 && t.z0 < OIL_Z1) {
      auto inOil = [&](float x, float z) { return t.has(std::min(x, -1261.f), z); };
      float oz0 = std::max(t.z0, OIL_Z0), oz1 = std::min(t.z1, OIL_Z1);
      // Asphalt-topped concrete landfill bulkhead (x = NJ_SHORE .. OIL_X)
      m.st = S(0x56575a, M_ASPHALT, .95f);
      m.quad({NJ_SHORE, Y, oz1}, {OIL_X, Y, oz1}, {OIL_X, Y, oz0}, {NJ_SHORE, Y, oz0});
      m.st = S(0x6b6154, M_STONE, .95f, 0, .6f);
      m.quad({OIL_X, RIVERBED, oz1}, {OIL_X, RIVERBED, oz0}, {OIL_X, Y, oz0}, {OIL_X, Y, oz1});
      if (oz0 == OIL_Z0) m.quad({OIL_X, RIVERBED, oz0}, {NJ_SHORE, RIVERBED, oz0}, {NJ_SHORE, Y, oz0}, {OIL_X, Y, oz0});
      if (oz1 == OIL_Z1) m.quad({NJ_SHORE, RIVERBED, oz1}, {OIL_X, RIVERBED, oz1}, {OIL_X, Y, oz1}, {NJ_SHORE, Y, oz1});
      if (fine) {
        solidBox({OIL_X - 1.2f, RIVERBED, oz0}, {OIL_X, Y, oz1}, SF_CONCRETE);
        if (oz0 == OIL_Z0) solidBox({NJ_SHORE, RIVERBED, oz0}, {OIL_X, Y, oz0 + 1.2f}, SF_CONCRETE);
        if (oz1 == OIL_Z1) solidBox({NJ_SHORE, RIVERBED, oz1 - 1.2f}, {OIL_X, Y, oz1}, SF_CONCRETE);
        indQuayEdge({OIL_X - .8f, Y, oz0}, {OIL_X - .8f, Y, oz1}, Y, true, oz0 < 840 && oz1 > 810);
      }
      // Refinery Wharf Access Road off River Rd at z = 860
      street_(t, {RIVER_RD + NJ_HW, Y + .006f, 860}, {OIL_X - 18, Y + .006f, 860}, NJ_HW, {RIVER_RD}, fine);
      // Relocated & upgraded 6-tank Diked Refinery Tank Farm (2 north of z=860, 4 south of z=860, completely clear of River Rd!)
      if (inOil(-1232, 814)) indTankFarm({-1232, Y, 814}, 2, 1, 10.5f, 11.5f, false, 0xdcdad2, 0xb83024, fine, &tIndRefinery);
      if (inOil(-1232, 932)) indTankFarm({-1232, Y, 932}, 2, 2, 10.5f, 11.5f, false, 0xd8dcd8, 0xd48e20, fine);
      // Overhead pipe bridge across Refinery Wharf Rd (z = 842 -> 878) + east pipe run onto the Tanker Finger Jetty
      if (inOil(-1226, 860)) indPipeBridge({-1226, Y, 842}, {-1226, Y, 878}, 6.8f, 3, fine);
      if (inOil(-1192, 898)) {
        // Concrete tanker finger jetty extending east to x = -1148 (south of container ship bow at z = 846)
        m.st = S(0x7c7870, M_SIDEWALK, .92f);
        m.quad({OIL_X, Y, 912}, {-1148, Y, 912}, {-1148, Y, 888}, {OIL_X, Y, 888});
        m.st = S(0x5c564c, M_STONE, .95f);
        m.bbox({OIL_X, RIVERBED, 888}, {-1148, Y - .02f, 912}, 4);
        if (fine) {
          solidBox({OIL_X, RIVERBED, 888}, {-1148, Y, 912}, SF_CONCRETE);
          indQuayEdge({OIL_X, Y, 911.4f}, {-1148, Y, 911.4f}, Y, true, true);
        }
        indPipeBridge({-1194, Y, 898}, {-1156, Y, 898}, 4.8f, 3, fine);
        indHarborBeacon({-1151, Y, 892}, true, fine);
        // Moored coastal oil tanker alongside the south face of the tanker jetty (z = 916..994, well clear of river channel)
        indCoastalTanker({-1166, 0, 994}, -PI * .5f, 78.f, 15.f, fine, true);
      }
      // Brick pump house + marine fire-foam control shed + port substation + high-mast floodlights
      if (inOil(-1282, 956)) indSubstation({-1282, Y, 956}, 18, 26, fine);
      if (inOil(-1282, 804)) {
        blk({-1290, Y, 788}, {-1274, Y + 6.5f, 820}, S(0x884232, M_BRICK, .9f), fine, SF_BRICK);
        docks({-1290, Y, 792}, {0, 0, 1}, {-1, 0, 0}, 24, 3, 4.0f, 3.8f, fine ? 2 : -1);
      }
      if (inOil(-1202, 838)) {
        blk({-1208, Y, 834}, {-1196, Y + 3.8f, 844}, S(0xa42420, M_CORRUGATE, .65f), fine, SF_METAL);
        if (fine)
          for (float bz : {848.f, 872.f}) prop(PR_BOLLARD, {-1198.f, Y, bz}, 0);
      }
      if (inOil(-1196, 778)) indHighMastLight({-1196, Y, 778}, 16.f, fine);
      if (inOil(-1196, 982)) indHighMastLight({-1196, Y, 982}, 16.f, fine);
    }
  }
  void boxcar(vec3 p, unsigned c, int name) {
    MB m = mb();
    m.st = S(c, M_CORRUGATE, .75f);
    m.bbox({p.x - 1.5f, p.y + 1.1f, p.z - 7}, {p.x + 1.5f, p.y + 4.2f, p.z + 7});
    m.st = S(0x2a2624, M_METAL, .7f);
    m.bbox({p.x - 1.3f, p.y + .8f, p.z - 7.4f}, {p.x + 1.3f, p.y + 1.1f, p.z + 7.4f});
    for (float z : {-5.2f, -3.6f, 3.6f, 5.2f})
      for (float s : {-.78f, .78f}) m.cyl({p.x + s - .06f, p.y + .55f, p.z + z}, {p.x + s + .06f, p.y + .55f, p.z + z}, .42f, .42f, 14);
    decal(m, {p.x + 1.52f, p.y + 2.2f, p.z + 5}, {0, 0, -7}, {0, 1.4f, 0}, tSay[name]);
    decal(m, {p.x - 1.52f, p.y + 2.2f, p.z - 5}, {0, 0, 7}, {0, 1.4f, 0}, tSay[name]);
    solidBox({p.x - 1.5f, p.y, p.z - 7}, {p.x + 1.5f, p.y + 4.2f, p.z + 7}, SF_METAL);
    rail({{p.x + 1.5f, p.y + 4.21f, p.z - 7}, {p.x + 1.5f, p.y + 4.21f, p.z + 7}}, SF_METAL, "Boxcar");
  }
  // Everything past the edge of play: more plateau, refinery flares, ridge lines, the far shores up and down the river. One call for the whole map.
  // A house of the towns nobody can reach: four walls, a pitched roof.
  void gabled(MB &m, Rng &r, vec3 p) {
    static const unsigned side[] = {0xe0dac8, 0xc0cacc, 0xcfc49f, 0xb0bca8, 0x8a4a38, 0xa06a4c}, rf[] = {0x4a4644, 0x5a4a40, 0x3c4246};
    const float w = r.r(3.8f, 5.2f), d = r.r(5, 6.5f), h = r.chance(.3f) ? 3.4f : 6.f, g = w * .75f;
    vec3 a = p + vec3{-d, 0, -w}, b = p + vec3{d, h, w};
    const Finish wall = S(rgb(side[r.i(6)]) * r.r(.8f, 1.05f), M_FACADE, .9f, 0, 1 / 8.f);
    m.st = wall;
    m.bbox(a, b, 12);
    vec3 r0{a.x, b.y + g, p.z}, r1{b.x, b.y + g, p.z};
    m.st = S(rf[r.i(3)], M_ROOF, .95f);
    m.quad({a.x - .4f, b.y - .2f, b.z + .4f}, {b.x + .4f, b.y - .2f, b.z + .4f}, r1, r0);
    m.quad({b.x + .4f, b.y - .2f, a.z - .4f}, {a.x - .4f, b.y - .2f, a.z - .4f}, r0, r1);
    m.st = S(rgb(side[r.i(6)]) * .9f, M_PLAIN, .9f);
    m.quad({a.x, b.y, a.z}, {a.x, b.y, b.z}, r0, r0);
    m.quad({b.x, b.y, b.z}, {b.x, b.y, a.z}, r1, r1);
  }
  // The Jersey side ends at a highway noise wall: concrete panels between posts that step with the ground, creeper and paint on some of them. The two roads
  // that meet it are closed off.
  void noiseWall(const Rect &t, bool fine) {
    const float X = MAP_X0 - 6, Z0 = NJ_TILE_NORTH + 35, Z1 = NJ_Z1 + 4;
    struct Run {
      vec2 a, b;
    };
    for (Run q : {Run{{X, Z1}, {X, Z0}}, Run{{X, Z0}, {NJ_SHORE, Z0}}, Run{{NJ_SHORE, Z1}, {X, Z1}}}) {
      vec2 d = norm(q.b - q.a);
      float L = len(q.b - q.a);
      int n = (int)roundf(L / 5);
      for (int i = 0; i < n; i++) {
        vec2 u = q.a + d * (L * i / n), v = q.a + d * (L * (i + 1) / n), c = (u + v) * .5f;
        if (!t.has(c.x, c.y)) continue;
        float ya = terrainY(u.x, u.y), yb = terrainY(v.x, v.y), w = L / n;
        if (fabsf(ya - yb) > 5) continue;
        const float lo = std::min(ya, yb) - .8f, hi = std::max(ya, yb) + 4.6f;
        Rng r((int)(c.x * 3 + c.y * 7));
        MB m = facade({u.x, 0, u.y}, {d.x, 0, d.y}, {-d.y, 0, d.x});
        m.st = S(rgb(0xa39780) * r.r(.88f, 1.06f), M_STONE, .92f, 0, .6f);
        m.bbox({0, lo, -.12f}, {w, hi, .12f}, 4);
        if (!fine) continue;
        m.st = S(0x8f8674, M_STONE, .9f, 0, 1);
        m.bbox({-.22f, lo, -.24f}, {.22f, hi + .25f, .24f}, 4);
        m.bbox({.22f, hi - .14f, -.18f}, {w - .22f, hi + .1f, .18f});
        m.bbox({.22f, hi - 1.5f, .12f}, {w - .22f, hi - 1.36f, .17f}, 16);  // the side on the wall, not the one one sees
        solidBox({std::min(u.x, v.x) - .15f, lo, std::min(u.y, v.y) - .15f}, {std::max(u.x, v.x) + .15f, hi, std::max(u.y, v.y) + .15f}, SF_CONCRETE);
        if (r.chance(.22f)) {
          const float h = r.r(.9f, 2.1f);
          foliage(m, {w * .5f, std::max(ya, yb) + h, .22f}, {w * .52f, h, .13f}, (int)(130 * h), r, .15f);
        } else if (r.chance(.10f))
          decal(m, {.8f, std::max(ya, yb) + .7f, .13f}, {3.4f, 0, 0}, {0, 1.4f, 0}, tTags[r.i(8)]);
      }
    }
    for (float z = Z0; z < Z1; z += 8)
      if (t.has(X - 6, z) && fabsf(z - BR_Z) > 10) {
        Rng r((int)(z * 5));
        grove(X - r.r(5, 14), NJ_Y, z + r.r(0, 6), r.r(9, 15), fall(r), (int)(z * 3) & 1023, fine);
      }
    auto shut = [&](vec3 p, float yaw) {
      if (!fine || !t.has(p.x, p.z)) return;
      MB m = mb();
      m.X = mAt(p, yaw);
      for (float s : {-1.f, 0.f, 1.f}) prop(PR_SAWHORSE, xform(m.X, {0, 0, s * 2.7f}), yaw);
      m.st = S(0x6a7072, M_METAL, .5f);
      for (float s : {-1.35f, 1.35f}) m.bbox({-1.5f, 0, s - .04f}, {-1.42f, 2.6f, s + .04f});
      board(xform(m.X, {-1.4f, 1.6f, 1.6f}), xdir(m.X, {0, 0, -3.2f}), {0, .97f, 0}, East::tClosed, .05f);
    };
    shut({X + 5, NJ_Y, BR_Z}, 0);
  }
  void horizon() {
    MB m = mb();
    m.st = S(0x62723e, M_GRASS, .95f);
    auto q = [&](float a, float b, float c, float d, float y) {
      for (float x = a; x < b - 1; x += 400)
        for (float z = c; z < d - 1; z += 400) {
          float e = std::min(b, x + 400), f = std::min(d, z + 400);
          m.quad({x, y, f}, {e, y, f}, {e, y, z}, {x, y, z});
        }
    };
    q(-4200, NJ_OLD_EDGE - 875, -3000, 3000, NJ_Y);
    q(NJ_OLD_EDGE - 875, NJ_OLD_EDGE, -3000, NJ_TILE_NORTH, NJ_Y);
    q(NJ_OLD_EDGE - 875, NJ_OLD_EDGE, 1200, 3000, NJ_Y);
    q(-1960, -1378, -3000, NJ_TILE_NORTH, NJ_Y);
    q(-1960, -1378, 1200, 3000, NJ_Y);
    m.st = S(0x687a40, M_GRASS, .95f);
    q(-1378, NJ_SHORE, -3000, NJ_TILE_NORTH, NJ_LOW);
    m.quad({NJ_SHORE, RIVERBED, -3000}, {NJ_SHORE, NJ_LOW, -3000}, {NJ_SHORE, NJ_LOW, NJ_TILE_NORTH}, {NJ_SHORE, RIVERBED, NJ_TILE_NORTH});
    q(-1378, NJ_SHORE, 1200, 3000, NJ_LOW);
    Rng r(2002);
    for (int s = 0; s < 2; s++)
      for (float z = s ? 1200.f : -3000; z < (s ? 3000.f : NJ_TILE_NORTH); z += 26) {
        float x = -1374 + r.r(-4, 4), h = r.r(-4, 1);
        m.st = S(rgb(0x6f665e) * r.r(.7f, 1.1f), M_ROCK, .95f);
        m.bbox({x - 6, 2, z}, {x + r.r(2, 8), NJ_Y + h, z + 26.2f}, 4);
        m.st = S(rgb(0x5a6a34) * r.r(.8f, 1.2f), M_GRASS, .95f);
        m.quad({x, 18, z + 26}, {x + 40, 2, z + 26}, {x + 40, 2, z}, {x, 18, z});
      }
    for (int i = 0; i < 150; i++) {
      float x = r.r(-2700, -1990) - NJ_EXTENSION, z = r.r(-2400, 2400), h = r.r(8, 13), w = r.r(14, 30), d = r.r(12, 24);
      if (r.chance(.12f)) h = r.r(24, 62);
      m.st = S(rgb(r.chance(.5f) ? 0x8a7a68 : 0x9a5a48) * r.r(.7f, 1.2f), M_FACADE, .9f, 0, r.i(8) / 8.f);
      m.bbox({x, NJ_Y, z}, {x + w, NJ_Y + h, z + d}, 4);
    }
    // the next towns: streets of gabled houses that thin out to the west, trees between them, and a wooded ridge behind
    for (int k = 0; k < 8; k++) {
      float x = -1996 - k * 92.f - NJ_EXTENSION;
      m.st = S(0x4c4c4e, M_ASPHALT, .95f);
      m.bbox({x - 4.5f, NJ_Y - 1, -2200}, {x + 4.5f, NJ_Y + .35f, 2200}, 4);
      for (float z = -2190; z < 2190; z += 14.5f)
        for (float s : {-1.f, 1.f}) {
          if (!r.chance(.80f - k * .07f)) {
            if (r.chance(.4f)) {
              float h = r.r(7, 13);
              m.crown({x + s * r.r(12, 40), NJ_Y + h * .55f, z}, {h * .5f, h * .5f, h * .5f}, rgb(fall(r)) * .8f, z);
            }
            continue;
          }
          gabled(m, r, {x + s * r.r(14, 17), NJ_Y, z});
        }
    }
    const int RN = 60, RM = 5;
    auto hill = [](int i, int j) {
      float z = -3000 + 6000.f * i / RN, u = (float)j / RM;
      return vec3{-2700 - 680 * u - NJ_EXTENSION, NJ_Y - 1 + sinf(u * 2.5f) * (46 + 62 * landNoise(z * .0021f, 5.5f) + 16 * landNoise(z * .013f, 1.7f)), z};
    };
    const uint32_t v0 = (uint32_t)m.out->v.size();
    for (int i = 0; i <= RN; i++)
      for (int j = 0; j <= RM; j++) {
        m.st = S(rgb(0x5c5a34) * r.r(.7f, 1.2f), M_GRASS, .95f);
        vec3 q = hill(i, j);
        m.vert(q, {.35f, .94f, 0}, {q.x, q.z});
      }
    for (int i = 0; i < RN; i++)
      for (int j = 0; j < RM; j++) {
        uint32_t a = v0 + i * (RM + 1) + j, b = a + RM + 1;
        m.tri(a, a + 1, b + 1);
        m.tri(a, b + 1, b);
      }
    for (int i = 0; i < 1200; i++) {
      int a = r.i(RN), b = i < 300 ? 0 : r.i(RM - 1);
      vec3 q = lerp(lerp(hill(a, b), hill(a + 1, b), r.f()), lerp(hill(a, b + 1), hill(a + 1, b + 1), r.f()), r.f());
      float h = r.r(12, 24);
      m.crown(q + vec3{0, h * .3f, 0}, {h, h * .6f, h * 1.2f}, rgb(fall(r)) * .62f, q.z);
    }
    for (int i = 0; i < 520; i++) {
      float x = r.r(-1950, -1330), z = i & 1 ? r.r(1210, 2300) : r.r(-2800, NJ_TILE_NORTH - 10), h = r.r(9, 16);
      m.crown({x, (x > -1375 ? 12 : NJ_Y) + h * .5f, z}, {h * .55f, h * .55f, h * .55f}, rgb(fall(r)) * .8f, x);
    }
    // refinery to the south-west: tanks, columns, striped stacks
    for (int i = 0; i < 26; i++) {
      float x = r.r(-2300, -2020) - NJ_EXTENSION, z = r.r(850, 1500), k = r.r(12, 26);
      m.st = S(rgb(0xd8d4c4) * r.r(.8f, 1.05f), M_PLAIN, .6f);
      m.cyl({x, NJ_Y, z}, {x, NJ_Y + r.r(9, 15), z}, k, k, 14);
    }
    for (int i = 0; i < 16; i++) {
      float x = r.r(-2200, -2020) - NJ_EXTENSION, z = r.r(900, 1300), h = r.r(26, 70);
      m.st = S(0x8a9294, M_METAL, .5f);
      m.cyl({x, NJ_Y, z}, {x, NJ_Y + h, z}, 2.6f, 2.0f, 8);
      if (i % 4 == 0)
        for (int k = 0; k < 6; k++) {
          m.st = S(k & 1 ? 0xf0ece2 : 0xc8301f, M_PLAIN, .6f);
          m.cyl({x + 14, NJ_Y + k * 14.f, z}, {x + 14, NJ_Y + k * 14.f + 14, z}, 3.2f - k * .2f, 3.0f - k * .2f, 10);
        }
      if (i % 5 == 0) {
        m.st = S(0xffa040, M_GLOW, .5f, 1);
        m.ball({x + 14, NJ_Y + (i % 4 ? h : 86.f) + 3, z}, {1.6f, 3.6f, 1.6f}, 7, 6);
      }
    }
    // across the East River: curved Queens / LIC shoreline, Roosevelt Island, low works, four striped chimneys, a soft-drink sign, and cantilever bridge
    for (float z = -3000; z < 3000; z += 40.f) {
      float zn = z + 40.f, qa = queensShoreX(z), qb = queensShoreX(zn);
      m.st = S(0x6a6e66, M_STONE, .9f);
      m.quad({qa, .4f, zn}, {3400, .4f, zn}, {3400, .4f, z}, {qb, .4f, z});
      m.quad({qa, RIVERBED, z}, {qb, RIVERBED, zn}, {qb, .4f, zn}, {qa, .4f, z});
    }
    // Roosevelt Island in the East River (z = -1560..-95, beneath the 59th St cantilever bridge)
    for (float z = -1560.f; z < -95.f; z += 22.f) {
      float zn = std::min(-95.f, z + 22.f);
      float ca = rooseveltCX(z), ha = rooseveltHW(z), cb = rooseveltCX(zn), hb = rooseveltHW(zn);
      if (ha < 1.f && hb < 1.f) continue;
      m.st = S(0x5c6e3c, M_GRASS, .94f);
      m.quad({cb - hb, 1.2f, zn}, {cb + hb, 1.2f, zn}, {ca + ha, 1.2f, z}, {ca - ha, 1.2f, z});
      m.st = S(0x807a6e, M_STONE, .92f, 0, .7f);
      m.quad({ca - ha, RIVERBED, z}, {cb - hb, RIVERBED, zn}, {cb - hb, 1.2f, zn}, {ca - ha, 1.2f, z});
      m.quad({cb + hb, RIVERBED, zn}, {ca + ha, RIVERBED, z}, {ca + ha, 1.2f, z}, {cb + hb, 1.2f, zn});
      if (ha > 14.f && (int)fabsf(z) % 44 < 22) {
        m.crown({ca - ha * .68f, 6.f, z + 8.f}, {5.f, 5.f, 5.f}, rgb(fall(r)) * .82f, z);
        m.crown({ca + ha * .68f, 6.f, z + 14.f}, {5.f, 5.f, 5.f}, rgb(fall(r)) * .82f, z + 2.f);
      }
    }
    // Roosevelt Island southern stone lighthouse & mid-century brick residential slabs
    {
      float lx = rooseveltCX(-160.f);
      m.st = S(0xa69e8e, M_STONE, .88f, 0, .8f);
      m.cyl({lx, 1.2f, -160.f}, {lx, 17.5f, -160.f}, 2.4f, 1.6f, 10);
      m.st = S(0xffd278, M_GLOW, .4f, .85f);
      m.ball({lx, 18.2f, -160.f}, {.8f, .9f, .8f}, 8, 6);
      for (float z = -1420.f; z < -320.f; z += 72.f) {
        if (fabsf(z + 1040.f) < 42.f) continue;  // clear of 59th St bridge deck
        float cx = rooseveltCX(z), hw = rooseveltHW(z);
        if (hw < 22.f) continue;
        float h = r.r(24.f, 54.f), bw = hw * .88f, bd = r.r(28.f, 48.f);
        m.st = S(rgb(r.chance(.5f) ? 0x945c48 : 0xb8a88e) * r.r(.82f, 1.1f), M_FACADE, .9f, 0, r.i(8) / 8.f);
        m.bbox({cx - bw * .55f, 1.2f, z - bd * .5f}, {cx + bw * .55f, 1.2f + h, z + bd * .5f}, 4);
      }
    }
    // Hudson River Coast Guard channel buoys & two moored river barges
    {
      static const vec3 buoys[] = {{-1020, WATER_Y, -1180}, {-740, WATER_Y, -980}, {-1040, WATER_Y, -510},
                                   {-735, WATER_Y, -180},  {-1035, WATER_Y, 220},  {-760, WATER_Y, 680}};
      for (int i = 0; i < 6; i++) {
        vec3 bp = buoys[i];
        bool red = (i & 1) == 0;
        m.st = S(red ? 0xc82820 : 0x1e7a42, M_METAL, .5f);
        m.cyl(bp + vec3{0, -.6f, 0}, bp + vec3{0, 1.1f, 0}, 1.3f, 1.1f, 10);
        m.cyl(bp + vec3{0, 1.1f, 0}, bp + vec3{0, 3.6f, 0}, .7f, .18f, 8);
        m.st = S(red ? 0xff4030 : 0x40ff80, M_GLOW, .4f, .9f);
        m.ball(bp + vec3{0, 3.9f, 0}, {.28f, .28f, .28f}, 6, 5);
      }
      static const vec2 barges[] = {{-1178.f, -840.f}, {-1160.f, 290.f}};
      for (vec2 bg : barges) {
        m.st = S(0x52342c, M_METAL, .8f);
        m.bbox({bg.x - 8.f, WATER_Y - .8f, bg.y - 26.f}, {bg.x + 8.f, .6f, bg.y + 26.f}, 4);
        m.st = S(0x7c6a52, M_ROOF, .95f);
        m.cyl({bg.x, .6f, bg.y - 10.f}, {bg.x, 3.8f, bg.y - 10.f}, 6.f, 1.2f, 10);
        m.cyl({bg.x, .6f, bg.y + 10.f}, {bg.x, 3.5f, bg.y + 10.f}, 6.f, 1.2f, 10);
      }
    }
    for (int i = 0; i < 360; i++) {
      float z = r.r(-2700, 2700), x = queensShoreX(z) + 14.f + r.f() * r.f() * 900, h = r.r(8, 26) + (r.chance(.05f) ? r.r(20, 60) : 0), w = r.r(20, 60), d = r.r(16, 50);
      m.st = S(rgb(r.chance(.5f) ? 0x8a5a48 : 0x8a8478) * r.r(.75f, 1.15f), M_FACADE, .9f, 0, r.chance(.6f) ? 6 / 8.f : r.i(8) / 8.f);
      m.bbox({x, 0, z}, {x + w, h, z + d}, 4);
    }
    for (int k = 0; k < 4; k++)
      for (int j = 0; j < 5; j++) {
        m.st = S(j == 4 ? 0xc8301f : j == 3 ? 0xf0ece2 : 0xa8a298, M_STONE, .8f);
        m.cyl({2235, j * 22.f, -360.f + k * 34}, {2235, j * 22.f + 22, -360.f + k * 34}, 5.4f - j * .4f, 5.0f - j * .4f, 14);
      }
    m.st = S(0x8a8478, M_STONE, .9f);
    m.bbox({2210, 0, -400}, {2280, 34, -230}, 4);
    float qSignX = queensShoreX(95.f) + 6.f;
    m.st = S(0x24282a, M_METAL, .6f);
    for (float z = 64; z < 130; z += 11) {
      m.bbox({qSignX, 0, z}, {qSignX + .6f, 21, z + .6f}, 4);
    }
    sign({qSignX - .4f, 6, 60}, {0, 0, 72}, {0, 15, 0}, tTown[29], 1);
    const float BZ = -1040;
    m.st = S(0x7a7464, M_METAL, .6f);
    auto top = [](float x) {
      float d = std::min(fabsf(x - 1990), fabsf(x - 2150));
      return 54 + 40 * expf(-d * .035f);
    };
    for (float x = 1800; x < 2420; x += 10)
      for (float z : {BZ - 12, BZ + 12}) {
        strut(m, {x, 42, z}, {x + 10, 42, z}, 1, 1.6f);
        strut(m, {x, top(x), z}, {x + 10, top(x + 10), z}, 1, 1.4f);
        strut(m, {x, 42, z}, {x + 10, top(x + 10), z}, .5f, .6f);
        strut(m, {x, top(x), z}, {x, 42, z}, .5f, .6f);
      }
    m.st = S(0x55555a, M_ASPHALT, .9f);
    m.bbox({1800, 41, BZ - 12}, {2420, 42, BZ + 12});
    for (float x : {1990.f, 2150.f}) {
      m.st = S(0x9a927e, M_STONE, .9f, 0, .7f);
      m.bbox({x - 5, -9, BZ - 15}, {x + 5, 40, BZ - 7}, 4);
      m.bbox({x - 5, -9, BZ + 7}, {x + 5, 40, BZ + 15}, 4);
      m.st = S(0x7a7464, M_METAL, .6f);
      for (float z : {BZ - 12, BZ + 12}) lathe(m, {x, 94, z}, {0, 1, 0}, {{1.4f, 0}, {.9f, 5}, {.05f, 14}}, 6);
    }
    // Close the distant NJ waterfront beyond the last detailed land tile.
    m.st = S(0x70695e, M_STONE, .94f);
    m.quad({NJ_SHORE, RIVERBED, 1200}, {NJ_SHORE, NJ_LOW, 1200}, {NJ_SHORE, NJ_LOW, 3000}, {NJ_SHORE, RIVERBED, 3000});
  }

  // ---- the East River front ----
  void east(int n, bool fine) {
    const float za = stZ(n + 1), zb = stZ(n), xw = avX(A1), xk = xw + 8, xd = EDR_X - EDR_HW, xe = EDR_X + EDR_HW;
    MB m = mb();
    Rng r(n * 53 + 9);
    m.st = S(0x434345, M_ASPHALT, .9f);
    m.quad({xw, 0, zb}, {xk, 0, zb}, {xk, 0, za}, {xw, 0, za});
    m.quad({xd, 0, zb}, {xe, 0, zb}, {xe, 0, za}, {xd, 0, za});
    auto cross_ = [](int s) { return s == 65 || s == 59 || s == 42 || s == 34; };
    float a = za + (cross_(n + 1) ? stHW(n + 1) : 0), b = zb - (cross_(n) ? stHW(n) : 0);
    if (cross_(n + 1)) m.quad({xk, 0, a}, {xd, 0, a}, {xd, 0, za}, {xk, 0, za});
    if (cross_(n)) m.quad({xk, 0, zb}, {xd, 0, zb}, {xd, 0, b}, {xk, 0, b});
    padPoly({{xk, a}, {xd - .02f, a}, {xd - .02f, b}, {xk, b}}, CURB, S(0xb4aca0, M_SIDEWALK, .9f), S(0xa09a92, M_STONE, .8f, 0, 1), CURB);
    // Curved East River esplanade & granite seawall tracing eastShoreX(z)
    const float eStep = 9.5f;
    for (float z = za; z < zb - .01f; z += eStep) {
      float zn = std::min(zb, z + eStep);
      float ea = eastShoreX(z), eb = eastShoreX(zn);
      Poly ep = {{xe, z}, {ea, z}, {eb, zn}, {xe, zn}};
      padPoly(ep, CURB, S(0xb4aca0, M_SIDEWALK, .9f), S(0xa09a92, M_STONE, .8f, 0, 1), CURB);
      if (fine) solidPoly(ep, RIVERBED, CURB, SF_CONCRETE);
      m.st = S(0x7c766a, M_STONE, .95f, 0, .6f);
      m.quad({eb, RIVERBED, zn}, {ea, RIVERBED, z}, {ea, 0, z}, {eb, 0, zn});  // the slab's own side covers the kerb
      float em = std::min(ea, eb);
      if (em > SHORE_E + 6.f) lawn(xe + 4.f, em - 3.5f, z, zn, CURB + .02f);
    }
    const Finish conc = S(0xb8b0a0, M_STONE, .85f, 0, 1);
    m.st = conc;
    float g0 = za + (cross_(n + 1) ? 16.f : n == 64 ? 24.f : 0), g1 = zb - (cross_(n) ? 16.f : n == 33 ? 24.f : 0);
    m.bbox({EDR_X - .22f, 0, g0}, {EDR_X + .22f, .82f, g1}, 4);
    if (n >= 43 && n <= 47)
      council(n, fine);
    else if (n == 37) {
      // Con-Power Station 37 East River Substation, Fuel Wharf & Overhead Pipe Bridge (keeps 759.7 skate tape clear!)
      indSubstation({1871.5f, CURB, 706.f}, 24.f, 28.f, fine);
      indTankFarm({1871.5f, CURB, 734.f}, 1, 2, 2.1f, 11.f, true, 0xd8d6ce, 0xc84824, fine, &tIndConPower);
      indPipeBridge({1886.2f, CURB, 722.f}, {1904.2f, CURB, 722.f}, 7.4f, 3, fine);
      // Fuel barge transfer wharf extending from East River esplanade + moored fuel barge
      const float wx0 = eastShoreX(722.f) - 2.f, wx1 = wx0 + 18.f;
      m.st = S(0x7c766c, M_SIDEWALK, .92f);
      m.quad({wx0, CURB + .004f, 742}, {wx1, CURB + .004f, 742}, {wx1, CURB + .004f, 702}, {wx0, CURB + .004f, 702});  // laps onto the esplanade
      m.st = S(0x5c5448, M_STONE, .95f);
      m.bbox({wx0, RIVERBED, 702}, {wx1, CURB - .02f, 742}, 4);
      if (fine) {
        solidBox({wx0, RIVERBED, 702}, {wx1, CURB, 742}, SF_CONCRETE);
        indQuayEdge({wx1 - .6f, CURB, 703}, {wx1 - .6f, CURB, 741}, CURB, true, true);
        indHighMastLight({wx0 + 2.f, CURB, 740}, 14.f, true);
      }
      indHarborBeacon({wx1 - 2.f, CURB, 704}, true, fine);
      indCoastalTanker({wx1 + 8.f, 0, 700}, PI * .5f, 44.f, 11.f, fine, false);
    } else if (n == 48 || n == 42 || n == 50 || n == 53 || n == 61 || n == 62) {
      lawn(xk + 4, xd - 1, a + 2, b - 2, CURB + .02f);
      for (int i = 0; i < 9; i++) grove(r.r(xk + 6, xd - 3), CURB, r.r(a + 4, b - 4), r.r(6, 10), fall(r), n * 10 + i, fine);
    } else {
      float x0 = xk + 4.6f, x1 = xd - 2, z0 = a + 1, z1 = b - 1, h = 26 + r.f() * r.f() * 90, sp = r.i(8);
      unsigned c = (const unsigned[]){0x8a5a48, 0xc8bca4, 0x9a8c7c, 0x7a4a3c, 0xb8b0a4}[r.i(5)];
      float mid = z0 + (z1 - z0) * r.r(.35f, .65f), h2 = r.r(18, 40);
      for (int k = 0; k < 2; k++) {
        float u = k ? mid + .3f : z0, v = k ? z1 : mid - .3f, H = k ? h2 : h;
        Finish f = S(k ? 0x94705c : c, M_FACADE, .9f, 0, (int)(sp + k * 3) % 8 / 8.f);
        vec3 cr[4] = {{x1, CURB, v}, {x1, CURB, u}, {x0, CURB, u}, {x0, CURB, v}};
        for (int s = 0; s < 4; s++) {
          vec3 p = cr[s], q = cr[(s + 1) % 4], d = norm(q - p);
          float w = len(q - p);
          MB g = facade(p, d, cross(d, vec3{0, 1, 0}));
          g.st = f;
          float U = (n * 4 + k * 2 + s) * 64.f;
          g.quadUV({0, 0, 0}, {w, 0, 0}, {w, H, 0}, {0, H, 0}, {U, 0, U + w, H});
        }
        m.st = S(0x5e5850, M_ROOF, .95f);
        m.quad({x0, CURB + H, v}, {x1, CURB + H, v}, {x1, CURB + H, u}, {x0, CURB + H, u});
        m.st = S(0xc8bfa8, M_STONE, .8f, 0, 1);
        m.bbox({x0 - .15f, CURB + H - .8f, u - .1f}, {x1 + .15f, CURB + H + .9f, v + .1f}, 12);
        m.bbox({x0 - .1f, CURB, u - .1f}, {x1 + .1f, CURB + 4.6f, v + .1f}, 12);
        if (fine) {
          solidBox({x0, 0, u}, {x1, CURB + H, v}, SF_BRICK);
          for (float z = u + 2; z < v - 3; z += 4.4f) {
            m.st = S(0x24343a, M_METAL, .12f, 0, .85f);
            m.bbox({x0 - .13f, CURB + .6f, z}, {x0 - .1f, CURB + 3.4f, z + 2.8f}, 60);
            m.bbox({x1 + .1f, CURB + .6f, z}, {x1 + .13f, CURB + 3.4f, z + 2.8f}, 60);
          }
          m.st = S(0x2a5a3a, M_CLOTH, .8f);
          m.box({x0 - 1.4f, CURB + 3.1f, (u + v) * .5f}, {1.3f, .1f, 1.5f});
        }
      }
    }
    if (!fine) return;
    solidBox({xk, -.5f, a}, {xd, CURB, b}, SF_CONCRETE);
    solidBox({EDR_X - .2f, 0, g0}, {EDR_X + .2f, .82f, g1}, SF_CONCRETE, true);
    rail({{EDR_X, .84f, g0}, {EDR_X, .84f, g1}}, SF_CONCRETE, "Drive Divider");
    for (float s : {-1.f, 1.f}) {
      line(EDR_X + s * .55f, g0, EDR_X + s * .55f, g1, .1f, 0xd8a81c);
      line(EDR_X + s * (EDR_HW - .4f), za, EDR_X + s * (EDR_HW - .4f), zb, .1f, 0xe8e4d8);
      for (float z = za + 3; z < zb - 3; z += 12) line(EDR_X + s * 3.7f, z, EDR_X + s * 3.7f, z + 3, .1f, 0xe8e4d8);
    }
    if (cross_(n)) {
      line(xk + 2, zb - .15f, xd - 5, zb - .15f, .1f, 0xd8a81c);
      for (float x = xk + 1.2f; x < xk + 1.3f; x += 1)
        for (float z = zb - 8; z < zb; z += 1.1f) line(x - 1, z, x + 1.4f, z, .5f, 0xe8e4d8);
      prop(PR_SIGNAL, {xd - .8f, 0, zb - stHW(n) - .8f}, PI / 2);
      prop(PR_SIGNAL, {xe + .6f, 0, zb + .1f - stHW(n)}, PI);
    }
    const float ra = n == 41 ? za + 3.3f : za, rb = n == 42 ? zb - 3.3f : zb;
    for (float z = ra; z < rb - .01f; z += 9.5f) {
      float zn = std::min(rb, z + 9.5f);
      tileRun(PR_RIVER_RAIL, {eastShoreX(z) - .4f, CURB, z}, {eastShoreX(zn) - .4f, CURB, zn}, 2.5f);
    }
    ladder({eastShoreX(za + 38), WATER_Y, za + 38}, 0, CURB - WATER_Y);
    for (float z = za + 8; z < zb - 4; z += 24) {
      float ex = eastShoreX(z + 9);
      prop(PR_LAMP, {xe + .7f, 0, z}, PI);
      prop(PR_BENCH, {ex - 1.6f, CURB, z + 9}, PI / 2);
      if (ex > SHORE_E + 9.f) grove(ex - 6.5f, CURB, z + 14, r.r(6.f, 8.5f), fall(r), n * 31 + (int)z, true);
      if (fabsf(z - a) > 6) prop(PR_LAMP, {xk + .6f, 0, z + 6}, PI);
      if (r.chance(.6f) && z + 15 > a + 1 && z + 15 < b - 1) prop(PR_TREE_A + r.i(3), {xk + 1.5f, CURB, z + 15});
    }
  }
  // The World Council: a marble-ended glass slab, a low hall with a saucer dome, a row of flags. Built tile by tile between 43rd and 48th Streets.
  void council(int n, bool fine) {
    MB m = mb();
    const float X0 = 1862, X1 = 1878;
    if (n == 46 || n == 45) {
      float z0 = n == 46 ? 18.f : 76, z1 = n == 46 ? 76.f : 112, H = 150;
      for (int s = 0; s < 2; s++) {
        MB q = facade({s ? X1 : X0, CURB, s ? z1 : z0}, {0, 0, s ? -1.f : 1.f}, {s ? 1.f : -1.f, 0, 0});
        float w = z1 - z0;
        q.st = S(0x6a9a94, M_CURTAIN, .15f, 0, 0);
        q.quadUV({0, 0, 0}, {w, 0, 0}, {w, H, 0}, {0, H, 0}, {z0 + 300, 0, z0 + 300 + w, H});
        q.st = S(0x8a928e, M_METAL, .5f);
        for (float y : {38.f, 78.f, 118.f}) q.bbox({0, y, 0}, {w, y + 3.4f, .12f}, 16);
      }
      m.st = S(0xe0dccf, M_STONE, .7f, 0, 1);
      if (n == 46)
        m.bbox({X0 - .3f, CURB, z0 - 1}, {X1 + .3f, H + 2, z0});
      else
        m.bbox({X0 - .3f, CURB, z1}, {X1 + .3f, H + 2, z1 + 1});
      m.bbox({X0 - .3f, H, z0}, {X1 + .3f, H + 2, z1});
      if (fine) solidBox({X0 - .3f, 0, z0 - (n == 46 ? 1 : 0)}, {X1 + .3f, H + 2, z1 + (n == 45 ? 1 : 0)}, SF_CONCRETE);
    }
    if (n == 47) {
      m.st = S(0xd8d4c6, M_STONE, .75f, 0, .4f);
      const int N = fine ? 20 : 8;
      patch(m, N, 1, [](float u, float v) {
        float z = lerp(-66, -4, u), h = 11 + 5 * powf(fabsf(u - .5f) * 2, 1.6f);
        return vec3{1885 - 0 * v, v * h, lerp(-4, -66, u) + 0 * z};
      });
      patch(m, N, 1, [](float u, float v) {
        float h = 11 + 5 * powf(fabsf(u - .5f) * 2, 1.6f);
        return vec3{1861.5f, v * h, lerp(-66, -4, u)};
      });
      patch(m, N, 1, [](float u, float v) {
        float h = 11 + 5 * powf(fabsf(u - .5f) * 2, 1.6f);
        return vec3{lerp(1885, 1861.5f, v), h, lerp(-4, -66, u)};
      });
      for (float z : {-66.f, -4.f}) m.quadFacing({1861.5f, CURB, z}, {1885, CURB, z}, {1885, 16, z}, {1861.5f, 16, z}, {0, 0, z < -35 ? -1.f : 1.f});
      m.st = S(0x8fb0a0, M_METAL, .4f, 0, .5f);
      lathe(m, {1873, 11.0f, -38}, {0, 1, 0}, {{9, 0}, {9, 1.2f}, {8, 2.6f}, {5, 4.2f}, {.1f, 5}}, fine ? 28 : 12);
      m.st = S(0x24343a, M_METAL, .12f, 0, .85f);
      m.bbox({1861.4f, CURB + .3f, -58}, {1861.5f, 6, -12}, 60);
      if (fine) solidBox({1861.5f, 0, -66}, {1885, 11, -4}, SF_CONCRETE);
    }
    if (n == 44 || n == 43) lawn(1861, 1886, stZ(n + 1) + 6, stZ(n) - 6, CURB + .02f);
    static const unsigned fc[] = {0xb0202c, 0x1f4a8a, 0xf2c21a, 0x2a7a4a, 0xf0ece2, 0xe8641c, 0x141414, 0x5a9ad0};
    Rng r(n * 3);
    for (float z = stZ(n + 1) + 3; z < stZ(n); z += 5.2f) {
      vec3 p{1858.6f, CURB, z};
      m.st = S(0xd8d8d2, M_METAL, .4f);
      m.cyl(p, p + vec3{0, 9, 0}, .07f, .05f, fine ? 7 : 3, false);
      int a = r.i(8), b = r.i(8), k = r.i(3);
      for (int i = 0; i < 3; i++) {
        m.st = S(fc[i == 1 ? b : k ? a : r.i(8)], M_CLOTH, .8f);
        float u0 = i / 3.f, u1 = (i + 1) / 3.f;
        m.quad(p + vec3{-u0 * 1.9f, 7.6f - u0 * .5f, .12f * sinf(u0 * 6)}, p + vec3{-u1 * 1.9f, 7.6f - u1 * .5f, .12f * sinf(u1 * 6)},
               p + vec3{-u1 * 1.9f, 8.8f - u1 * .3f, .12f * sinf(u1 * 6)}, p + vec3{-u0 * 1.9f, 8.8f - u0 * .3f, .12f * sinf(u0 * 6)});
      }
    }
    if (n == 45 && fine) {
      fountainAt({1868, CURB, 132});
      say(22, {1859.4f, CURB + .5f, 124}, {0, 0, -9}, .8f);
      m.st = S(0xb8b0a0, M_STONE, .8f, 0, 1);
      m.bbox({1859.4f, CURB, 114.6f}, {1859.9f, CURB + 1.5f, 124.4f}, 4);
      solidBox({1859.4f, 0, 114.6f}, {1859.9f, CURB + 1.5f, 124.4f}, SF_CONCRETE, true);
    }
  }
  void fountainAt(vec3 c) {
    MB m = mb();
    m.st = S(0xb8b0a0, M_STONE, .8f, 0, 1);
    lathe(m, c, {0, 1, 0}, {{5, 0}, {5, .5f}, {5, .5f}, {4.6f, .5f}, {4.6f, .5f}, {4.6f, .1f}}, 32);
    m.st = S(0x3a7a8a, M_WATER, .06f);
    m.cyl(c, c + vec3{0, .34f, 0}, 4.6f, 4.6f, 32);
    m.st = S(0x5a7a6a, M_METAL, .4f, 0, .6f);
    lathe(m, c, {0, 1, 0}, {{.9f, .3f}, {.3f, 1.2f}, {1.4f, 2.2f}, {1.3f, 2.3f}, {.1f, 2.1f}}, 18);
    solid(SOL_CYL, c, {5, 0, 5}, 0, c.y - .2f, c.y + .5f, c.y + .5f, SF_CONCRETE);
    std::vector<vec3> p;
    for (int i = 0; i < 28; i++) {
      float a = TAU * i / 28;
      p.push_back({c.x + cosf(a) * 5, c.y + .52f, c.z + sinf(a) * 5});
    }
    rail(p, SF_CONCRETE, "Council Fountain", true);
  }
  void eastNear(int n) {
    east(n, true);
    extVignettesIn(VZ_EAST, avX(A1), SHORE_E, stZ(n + 1), stZ(n), true);
  }
  void eastFar(int n) {
    east(n, false);
    extVignettesIn(VZ_EAST, avX(A1), SHORE_E, stZ(n + 1), stZ(n), false);
  }
  // ---- printed matter: two atlas pages ----
  inline static vec4 tGreen[16], tLine[4], tStars, tSay[64], tTown[34], tRoad[8];
  // Highway sign: green (or another colour) with a white border. lines: text, size, and an optional shield before it.
  static void highway(Paint &p, unsigned bg, std::vector<std::pair<const char *, float>> lines, const char *foot = nullptr) {
    p.all(bg);
    p.frame(0xf4f4ee, 9, 5);
    float sum = 0;
    for (auto &l : lines) sum += l.second * 1.18f;
    float y0 = foot ? 52 : 8, y = y0 + (p.h - y0 - 8 + sum) * .5f;
    for (auto &l : lines) {
      y -= l.second * 1.18f;
      p.text(l.first, F_HELV, l.second, p.w * .5f, y + l.second * .56f, 0xf4f4ee, p.w - 50);
    }
    if (foot) {
      p.fill(0xf2c21a, 14, 14, p.w - 28, 44);
      p.text(foot, F_HELV, 34, p.w * .5f, 36, 0x141414, p.w - 60);
    }
  }
  static void arrow(Paint &p, unsigned c, float x, float y, float s, float a) {
    auto R_ = [&](float u, float v) { return vec2{x + (u * cosf(a) - v * sinf(a)) * s, y + (u * sinf(a) + v * cosf(a)) * s}; };
    p.poly(c, {R_(-1, -.16f), R_(.25f, -.16f), R_(.25f, .16f), R_(-1, .16f)});
    p.poly(c, {R_(.1f, -.55f), R_(1, 0), R_(.1f, .55f)});
  }
  inline static vec4 tStop;
  void paintJersey() {
    paintBluff();
    for (int i = 0; i < 2; i++)
      tAirfield[i] = gAtlas.add(512, 96, [i](Paint &p) {
        p.all(0x173052);
        p.frame(0xd8c89a, 4, 2);
        p.text(i ? "PALISADE AIRFIELD" : "HUDSON MUNICIPAL", F_COND, 44, 256, 56, 0xffedbb, 480);
        p.text(i ? "GENERAL AVIATION  *  NJ" : "NYC WATERFRONT AIRPARK  *  ELEV 10 FT", F_HELV, 16, 256, 20, 0xc8d8e8, 470);
      });
    tAirHangar[0] = gAtlas.add(512, 96, [](Paint &p) {
      p.all(0x1e2c3a);
      p.frame(0xe8b830, 4, 2);
      p.text("HANGAR 1  *  CHARTER & MAINT", F_COND, 38, 256, 54, 0xf4ecd8, 480);
      p.text("HUDSON VALLEY AVIATION  *  EST. 1954", F_HELV, 16, 256, 20, 0xe8b830, 470);
    });
    tAirHangar[1] = gAtlas.add(512, 96, [](Paint &p) {
      p.all(0x283430);
      p.frame(0xd8d0be, 4, 2);
      p.text("HANGAR 2  *  FLIGHT SCHOOL", F_COND, 40, 256, 54, 0xf4ecd8, 480);
      p.text("AIR COURIER  *  TIE-DOWNS  *  AVIONICS", F_HELV, 16, 256, 20, 0xc8d4c8, 470);
    });
    tAirDispatch = gAtlas.add(384, 96, [](Paint &p) {
      p.all(0x14263c);
      p.frame(0xf2b21a, 4, 2);
      p.text("FLIGHT DISPATCH", F_IMPACT, 38, 192, 58, 0xfdf6e4, 356);
      p.text("AIR COURIER  *  FLIGHT SCHOOL  *  OPS", F_HELV, 15, 192, 22, 0xf2b21a, 356);
    });
    tAirFuel = gAtlas.add(384, 80, [](Paint &p) {
      p.all(0x9e1c1c);
      p.frame(0xf4f0e4, 3, 2);
      p.text("AVGAS 100LL  *  JET-A", F_COND, 34, 192, 48, 0xffffff, 360);
      p.text("FLAMMABLE  *  NO SMOKING  *  GROUND AIRCRAFT", F_HELV, 13, 192, 18, 0xffe080, 360);
    });
    tStop = gAtlas.add(200, 200, [](Paint &p) {
      std::vector<vec2> o;
      for (int i = 0; i < 8; i++) {
        float a = TAU * (i + .5f) / 8;
        o.push_back({100 + cosf(a) * 98, 100 + sinf(a) * 98});
      }
      p.poly(0xffffff, o);
      for (auto &q : o) q = {100 + (q.x - 100) * .93f, 100 + (q.y - 100) * .93f};
      p.poly(0xb3141b, o);
      p.text("STOP", F_COND, 76, 100, 100, 0xffffff, 160);
    });
    Atlas &A = gAtlas;
    auto G = [&](int i, std::vector<std::pair<const char *, float>> l, const char *foot = nullptr, unsigned bg = 0x0c5a3a) {
      tGreen[i] = A.add(500, 180, [&](Paint &p) { highway(p, bg, l, foot); });
    };
    G(0, {{"HUDSON BRIDGE", 56}, {"New Jersey", 48}}, "ALL LANES");
    G(1, {{"10 Avenue", 56}, {"W 57 St  Midtown", 48}}, "SIGNAL AHEAD");
    G(2, {{"Palisade Heights", 54}, {"Jersey Turnpike", 50}}, "TOLL AHEAD");
    tGreen[3] = A.add(500, 180, [](Paint &p) {
      highway(p, 0x0c5a3a, {{"West Side Hwy", 54}, {"12 Avenue", 48}}, "EXIT 1    RIGHT LANE");
      arrow(p, 0xf4f4ee, 448, 100, 30, -PI / 4);
    });
    G(4, {{"TOLL PLAZA  1/2 MILE", 44}, {"Cars $6   Trucks $6 per axle", 34}}, "QUIKTAG  ALL LANES");
    G(5, {{"Manhattan", 60}, {"W 57 St   West Side Hwy", 38}});
    G(6, {{"Boulevard East", 52}, {"Palisade Av   Bergenline Av", 38}}, "TOLLS");
    G(7, {{"HUDSON BRIDGE", 52}, {"New York City", 48}}, "SPEED LIMIT 45");
    tGreen[8] = A.add(500, 214, [](Paint &p) { highway(p, 0x0c5a3a, {{"HUDSON BRIDGE", 54}, {"New Jersey", 50}}, "TOLL BRIDGE"); });
    tLine[0] = A.add(300, 102, [](Paint &p) {
      p.all(0x1f3f7a);
      p.frame(0xf4f4ee, 5, 3);
      p.text("WELCOME TO", F_HELV, 24, 150, 78, 0xf4f4ee);
      p.text("NEW JERSEY", F_ROCK, 42, 150, 38, 0xf7d95a, 280);
    });
    tLine[1] = A.add(300, 102, [](Paint &p) {
      p.all(0x1f3f7a);
      p.frame(0xf4f4ee, 5, 3);
      p.text("WELCOME TO", F_HELV, 24, 150, 78, 0xf4f4ee);
      p.text("NEW YORK", F_ROCK, 42, 150, 38, 0xf7d95a, 280);
    });
    tLine[2] = A.add(900, 156, [](Paint &p) {
      p.text("HUDSON RIVER BRIDGE", F_COPPER, 74, 450, 108, 0x6e6452, 860);
      p.text("A.D.  MCMXXXI", F_COPPER, 44, 450, 34, 0x6e6452);
    });
    // plain lettering: text, face, ground, letters, and a second line
    struct T {
      int k;
      const char *s;
      const char *font;
      unsigned bg, fg;
      int w, h;
      const char *sub;
    };
    static const T say[] = {{1, "USS VIGILANCE", F_ROCK, 0x1f2f55, 0xf4f0e4, 500, 104, "SEA AIR AND SPACE MUSEUM"},
                            {2, "11", F_HELV, 0, 0xf0ece2, 200, 200, nullptr},
                            {3, "NO STEP", F_HELV, 0xb01c1c, 0xffffff, 120, 30, nullptr},
                            {4, "577", F_HELV, 0, 0xe8e4d8, 220, 76, nullptr},
                            {5, "AEROLINEA ATLANTICA", F_FUTURA, 0, 0x1f3f7a, 620, 44, nullptr},
                            {6, "MERIDIAN STAR", F_COPPER, 0, 0xf4f0e4, 520, 56, nullptr},
                            {7, "PASSENGER SHIP TERMINAL", F_HELV, 0x2f5f86, 0xf4f4ee, 800, 54, nullptr},
                            {8, "HUDSON TEES", F_IMPACT, 0x16402c, 0xf7e27a, 800, 62, nullptr},
                            {9, "MIDTOWN HELIPORT", F_HELV, 0x1f3f7a, 0xffffff, 540, 46, nullptr},
                            {10, "W 60 ST YARDS", F_ROCK, 0, 0xc8b8a0, 420, 64, nullptr},
                            {11, "MARINE TRANSFER STATION", F_COND, 0x3c5a4a, 0xe8e4d8, 560, 54, nullptr},
                            {12, "PIER 94  EXPO HALL", F_FUTURA, 0x2a2a30, 0xffffff, 700, 44, nullptr},
                            {13, "MARINE COMPANY 4", F_ROCK, 0x8a1c1c, 0xf7d95a, 440, 44, nullptr},
                            {14, "FIRE BOAT", F_HELV, 0, 0xffffff, 400, 46, nullptr},
                            {15, "USS VIGILANCE", F_HELV, 0x1f2f55, 0xf4f0e4, 420, 92, "ADULTS $14  KIDS $7  VETS FREE"},
                            {16, "HARBOR RING CRUISES", F_FUTURA, 0x2a7a4a, 0xffffff, 560, 64, nullptr},
                            {17, "THE RUSTY ANCHOR", F_BRUSH, 0x20303a, 0xffd060, 480, 46, nullptr},
                            {18, "TRANS-HUDSON FERRY", F_HELV, 0x1f3f8a, 0xffffff, 640, 46, nullptr},
                            {19, "TRANS-HUDSON", F_HELV, 0, 0x1f3f8a, 480, 54, nullptr},
                            {20, "TOW POUND  CASH ONLY", F_COND, 0xf2c21a, 0x141414, 560, 36, nullptr},
                            {22, "WORLD COUNCIL", F_COPPER, 0, 0x5a5444, 480, 48, nullptr},
                            {21, "ELEVENTH AV COLD STORAGE", F_ROCK, 0, 0xe8dcc0, 700, 42, nullptr},
                            {32, "KESTREL LINE", F_HELV, 0, 0xf4f4ee, 300, 60, nullptr},
                            {33, "OROSUN", F_IMPACT, 0, 0xf7e27a, 300, 60, nullptr},
                            {34, "NORDHAV", F_HELV, 0, 0xffffff, 300, 60, nullptr},
                            {35, "BLUE CAPE", F_FUTURA, 0, 0xd8ecff, 300, 60, nullptr},
                            {36, "TRANSPAC 7", F_COND, 0, 0xf4f4ee, 300, 60, nullptr},
                            {37, "MARISOL", F_BRUSH, 0, 0xffffff, 300, 60, nullptr},
                            // Small watercraft hull names & registrations (white text tinted at draw time for crisp contrast)
                            {40, "HUDSON BELLE", F_BRUSH, 0, 0xffffff, 240, 40, nullptr},
                            {41, "SALLY MAE", F_BRUSH, 0, 0xffffff, 220, 40, nullptr},
                            {42, "NO WAKE", F_IMPACT, 0, 0xffffff, 200, 40, nullptr},
                            {43, "CHOP CHASER", F_COND, 0, 0xffffff, 240, 40, nullptr},
                            {44, "PIER PRESSURE", F_FUTURA, 0, 0xffffff, 250, 40, nullptr},
                            {45, "MISS LORRAINE", F_COPPER, 0, 0xffffff, 250, 40, nullptr},
                            {46, "SALTY DOG", F_ROCK, 0, 0xffffff, 220, 40, nullptr},
                            {47, "WEEHAWK QUEEN", F_COND, 0, 0xffffff, 250, 40, nullptr},
                            {48, "BLUE MARLIN", F_FUTURA, 0, 0xffffff, 230, 40, nullptr},
                            {49, "RIVER JET 99", F_IMPACT, 0, 0xffffff, 230, 40, nullptr},
                            {50, "PALISADE RUNNER", F_COND, 0, 0xffffff, 260, 40, nullptr},
                            {51, "NY 4821 AK", F_HELV, 0, 0xffffff, 220, 36, nullptr}};
    for (auto &t : say)
      tSay[t.k] = A.add(t.w, t.h, [&](Paint &p) {
        if (t.bg) p.all(t.bg);
        float y = t.sub ? t.h * .62f : t.h * .5f, z = t.sub ? t.h * .5f : t.h * .78f;
        p.text(t.s, t.font, z, t.w * .5f, y, t.fg, t.w * .92f);
        if (t.sub) p.text(t.sub, F_HELV, t.h * .2f, t.w * .5f, t.h * .2f, t.fg, t.w * .9f);
      });
    G(9, {{"JERSEY TURNPIKE", 48}, {"Pay Toll Ahead   West  South", 34}}, "TRUCKS KEEP RIGHT");
    // the town's shop fronts and signs: name, second line, face, ground, letters, trim, script size
    struct B {
      int k;
      const char *s, *sub, *font;
      unsigned bg, fg, trim;
      int w, h;
    };
    static const B town[] = {{0, "PALCO", nullptr, F_IMPACT, 0xf0ece2, 0xd8301f, 0x1f4a8a, 300, 30},
                             {1, "PALCO MART", nullptr, F_HELV, 0xd8301f, 0xffffff, 0xffffff, 440, 30},
                             {4, "THE CHROMIUM DINER", "OPEN 24 HOURS", F_BRUSH, 0, 0xff4060, 0, 640, 80},
                             {5, "SUDZ  CAR WASH", nullptr, F_IMPACT, 0x1f5fb0, 0xffffff, 0xf2c21a, 480, 86},
                             {8, "FOOD-A-MART", nullptr, F_ROCK, 0xb01c1c, 0xffffff, 0xf2c21a, 380, 60},
                             {9, "HUDSON CARPETS", nullptr, F_COND, 0xf2c21a, 0x141414, 0x141414, 380, 60},
                             {10, "TV BARN", nullptr, F_IMPACT, 0x141414, 0xf2c21a, 0xd8301f, 380, 60},
                             {11, "SOL Y MAR BAKERY", nullptr, F_BRUSH, 0x2a7a8a, 0xffffff, 0xf7e27a, 380, 60},
                             {12, "DISCOUNT LIQUORS", nullptr, F_HELV, 0x1f5a34, 0xffffff, 0xffffff, 380, 60},
                             {13, "NAIL PALACE", nullptr, F_COPPER, 0xd86a9a, 0xffffff, 0xffffff, 380, 60},
                             {14, "MARINO'S PIZZA", nullptr, F_ROCK, 0xf0ece2, 0xb01c1c, 0x1f5a34, 380, 60},
                             {16, "ST. BRENDAN", "SUNDAY  8  10  NOON", F_COPPER, 0x2a2a30, 0xf0ece2, 0xc8b070, 260, 130},
                             {18, "PALISADE HEIGHTS ENGINE CO. 3", nullptr, F_ROCK, 0, 0x5a1c14, 0, 700, 40},
                             {19, "TRI-COUNTY COLLISION", "FREE ESTIMATES  24 HR TOWING", F_COND, 0x2a4a86, 0xffffff, 0xf2c21a, 760, 40},
                             {20, "HONEST GUS", "NO CREDIT?  NO PROBLEM!", F_IMPACT, 0xf2c21a, 0xb01c1c, 0x1f3f9a, 560, 82},
                             {21, "MIDTOWN VIEW", "PALISADE HEIGHTS PARKS DEPT", F_FUTURA, 0x3a4a3a, 0xf0ece2, 0xc8b070, 280, 140},
                             {23, "GARDEN STATE EXPORT", "CARS BOUGHT  NO QUESTIONS", F_COND, 0x24303a, 0xf2c21a, 0xf2c21a, 340, 56},
                             {24, "WEEHAWK TERMINAL WAREHOUSE", nullptr, F_ROCK, 0, 0xf0e4c8, 0, 1000, 46},
                             {25, "CLIFFSIDE MARINA", "BAIT  FUEL  SLIPS", F_BRUSH, 0x1f3f5a, 0xffffff, 0xf2c21a, 380, 40},
                             {30, "EAT", "BREAKFAST ALL DAY   PIE ALL NIGHT", F_IMPACT, 0x1f6a72, 0xfff2d8, 0xffd060, 420, 120},
                             {31, "PALISADE HOSPITAL", "EMERGENCY  *  24 HOURS", F_HELV, 0xf6f2e8, 0xc62828, 0x20242c, 640, 88},
                             {32, "PALISADE HEIGHTS POLICE", "PRECINCT HEADQUARTERS", F_HELV, 0x1b3668, 0xffffff, 0xf2c21a, 640, 88},
                             {28, "HARGROVE OIL", nullptr, F_HELV, 0, 0x1f4a8a, 0, 400, 100}};
    for (auto &t : town)
      tTown[t.k] = A.add(t.w, t.h, [&](Paint &p) {
        if (t.bg) {
          p.all(t.bg);
          if (t.h > 50) p.frame(t.trim, 5, 3);
        }
        p.text(t.s, t.font, t.sub ? t.h * .50f : t.h * .70f, t.w * .5f, t.sub ? t.h * .62f : t.h * .5f, t.fg, t.w * .9f);
        if (t.sub) p.text(t.sub, F_HELV, t.h * .20f, t.w * .5f, t.h * .21f, t.bg ? t.trim : t.fg, t.w * .88f);
      });
    tTown[2] = A.add(180, 135, [](Paint &p) {
      p.all(0xf0ece2);
      p.fill(0xd8301f, 0, 88, 180, 47);
      p.text("PALCO", F_IMPACT, 40, 90, 111, 0xffffff);
      p.text("REG  1.39", F_HELV, 28, 90, 64, 0x141414, 164);
      p.text("SUP  1.57", F_HELV, 28, 90, 26, 0x141414, 164);
    });
    tTown[3] = A.add(320, 240, [](Paint &p) {
      p.all(0x2f7a86);
      p.frame(0xf7e27a, 8, 6);
      star(p, 0xf7e27a, 262, 190, 34, 5);
      p.text("SKYVIEW", F_BRUSH, 78, 150, 170, 0xffffff, 280);
      p.text("MOTOR LODGE", F_HELV, 30, 160, 108, 0xffffff, 280);
      p.fill(0xd8301f, 24, 26, 272, 48);
      p.text("POOL  CABLE  VACANCY", F_COND, 32, 160, 50, 0xffffff, 256);
    });
    tTown[17] = A.add(1000, 230, [](Paint &p) {
      p.text("PALISADE", F_ROCK, 108, 500, 166, 0x1f3f6a, 960);
      p.text("HEIGHTS", F_ROCK, 108, 500, 56, 0x1f3f6a, 960);
    });
    tTown[22] = A.add(280, 326, [](Paint &p) {
      p.all(0xf0ece2);
      p.fill(0x8a4a38, 0, 250, 280, 76);
      p.text("HEIGHTS PLAZA", F_ROCK, 36, 140, 288, 0xffffff, 260);
      static const char *s[] = {"FOOD-A-MART", "HUDSON CARPETS", "TV BARN", "SOL Y MAR", "LIQUORS"};
      static const unsigned c[] = {0xb01c1c, 0x141414, 0x1f3f9a, 0x2a7a8a, 0x1f5a34};
      for (int i = 0; i < 5; i++) {
        p.fill(c[i], 12, 204 - i * 48.f, 256, 40);
        p.text(s[i], F_HELV, 26, 140, 224 - i * 48.f, 0xffffff, 240);
      }
    });
    tTown[33] = A.add(128, 128, [](Paint &p) {
      p.all(0xf8f5ec);
      p.frame(0xc62828, 5, 4);
      p.fill(0xd93025, 48, 22, 32, 84);
      p.fill(0xd93025, 22, 48, 84, 32);
    });
    tTown[26] = A.add(1000, 142, [](Paint &p) { p.text("MONTALVO COFFEE", F_ROCK, 112, 500, 74, 0xff3a28, 980); });
    tTown[27] = A.add(260, 260, [](Paint &p) {
      p.poly(0xff3a28, {{40, 130}, {60, 34}, {160, 34}, {180, 130}});
      p.fill(0xff3a28, 20, 16, 180, 12);
      for (int i = 0; i < 20; i++) {
        float a = -1.4f + 2.8f * i / 19;
        p.disc(0xff3a28, 180 + cosf(a) * 32, 88 + sinf(a) * 30, 8);
      }
      for (int k = 0; k < 3; k++)
        for (int i = 0; i < 40; i++) {
          float v = i / 39.f;
          p.disc(0xffe0b0, 70 + k * 40 + sinf(v * 7 + k) * 10, 148 + v * 92, 5.5f - v * 2);
        }
    });
    tTown[29] = A.add(1000, 208, [](Paint &p) { p.text("Sparkle Cola", F_BRUSH, 190, 500, 108, 0xff2a2a, 980); });
    tRoad[0] = A.add(140, 140, [](Paint &p) {
      p.poly(0x141414, {{70, 2}, {138, 70}, {70, 138}, {2, 70}});
      p.poly(0xf2c21a, {{70, 8}, {132, 70}, {70, 132}, {8, 70}});
      for (int i = 0; i < 24; i++) {
        float t = i / 23.f;
        p.disc(0x141414, 70 + sinf(t * TAU) * 16, 34 + t * 66, 5);
      }
      arrow(p, 0x141414, 70, 104, 14, PI / 2);
    });
    tRoad[1] = A.add(700, 88, [](Paint &p) {
      p.all(0xf2c21a);
      p.frame(0x141414, 6, 4);
      p.text("PALISADE MX  QUARRY RACEWAY", F_IMPACT, 50, 350, 44, 0x141414, 650);
    });
    tRoad[2] = A.add(900, 56, [](Paint &p) {
      p.all(0x14402c);
      p.text("HUDSON BRIDGE    TOLL PLAZA", F_HELV, 40, 450, 28, 0xf4f4ee, 860);
    });
    tRoad[3] = A.add(260, 80, [](Paint &p) {
      p.all(0x0c0c0e);
      p.text("CASH  $6.00", F_COND, 50, 130, 40, 0xffb030, 240);
    });
    tRoad[4] = A.add(260, 80, [](Paint &p) {
      p.all(0x5a2a8a);
      p.text("QUIKTAG", F_HELV, 46, 130, 40, 0xffffff, 230);
    });
    for (int i = 0; i < 2; ++i)
      tRoad[5 + i] = A.add(384, 128, [i](Paint &p) {
        p.all(0x125437);
        p.frame(0xf4f4e8, 4, 4);
        arrow(p, 0xf4f4e8, 43, 64, 24, PI / 2);
        p.text(i ? "OCEAN CITY" : "CASINO CITY", F_COND, 49, 219, 81, 0xf4f4e8, 286);
        p.text(i ? "BOARDWALK" : "HOTELS", F_HELV, 24, 219, 34, 0xffda73, 272);
      });
    tStars = A.add(270, 500, [](Paint &p) {
      for (int i = 0; i < 13; i++) p.fill(i & 1 ? 0xf0ece2 : 0xb0202c, i * 270.f / 13, 0, 270 / 13.f + .5f, 500);
      float cw = 270 * 7 / 13.f, ch = 200;
      p.fill(0x26356a, 0, 500 - ch, cw, ch);
      for (int r = 0; r < 11; r++)
        for (int c = 0; c < 9; c++)
          if (!((r + c) & 1)) star(p, 0xf0ece2, (c + 1) * cw / 10, 500 - ch + (r + 1) * ch / 12, 6.4f, 5, .42f, 0);
    });
  }
  void stopSignProp() {
    MB m = mb();
    m.st = S(0x9aa0a2, M_METAL, .5f);
    m.cyl({0, 0, 0}, {0, 2.6f, 0}, .035f, .035f, 6);
    decal(m, {.38f, 1.85f, .05f}, {-.76f, 0, 0}, {0, .76f, 0}, tStop);
    decal(m, {-.38f, 1.85f, -.05f}, {.76f, 0, 0}, {0, .76f, 0}, tStop);
    solid(SOL_CYL, {0, 0, 0}, {.05f, 0, .05f}, 0, 0, 2.6f, 2.6f, SF_METAL, true);
  }
  void waterFar() {
    MB m = mb();
    m.st = S(0x2a4a50, M_RIVER, .05f, 0, .3f);
    for (float x = -3400; x < 3400; x += 200)
      for (float z = -3600; z < 3000; z += 200) {
        // Only skip squares completely inland. Keep a single 10 m wave grid
        // across the new channel, including the former gap between the rivers.
        if (x >= SHORE_W && x + 200 <= SHORE_E && z >= stZ(ST_FULL) && z + 200 <= stZ(32)) continue;
        bool detailed = z >= -2800 && z < MAP_Z1 + 200 && x >= -1400 && x < 2400;
        float step = detailed ? 10.f : 200.f;
        for (float ix = x; ix < x + 200; ix += step)
          for (float iz = z; iz < z + 200; iz += step) {
            // Never emit river surface quads inland of Manhattan's Hudson shore (prevents water slicing into the Manhattan tunnel bore).
            if (iz >= stZ(ST_FULL) && iz + step <= stZ(32) && ix >= SHORE_W && ix + step <= SHORE_E) continue;
            float qx1 = ix + step;
            if (iz >= stZ(ST_FULL) && iz + step <= stZ(32) && ix < SHORE_W && qx1 > SHORE_W) qx1 = SHORE_W;
            // Cut river surface out of the NJ Tunnel Quay & open-cut portal ramp so water never pokes through the descending road.
            if (ix >= NJ_SHORE - 40.f && ix < TUN_NJ_X1 && iz + step > TUN_NJ_Z0 && iz < TUN_NJ_Z1) {
              if (iz < TUN_NJ_Z0)
                m.quad({ix, WATER_Y, TUN_NJ_Z0}, {qx1, WATER_Y, TUN_NJ_Z0}, {qx1, WATER_Y, iz}, {ix, WATER_Y, iz});
              if (iz + step > TUN_NJ_Z1)
                m.quad({ix, WATER_Y, iz + step}, {qx1, WATER_Y, iz + step}, {qx1, WATER_Y, TUN_NJ_Z1}, {ix, WATER_Y, TUN_NJ_Z1});
              continue;
            }
            m.quad({ix, WATER_Y, iz + step}, {qx1, WATER_Y, iz + step}, {qx1, WATER_Y, iz}, {ix, WATER_Y, iz});
          }
      }
    horizon();
  }
  // Deterministic real-vehicle parking spots outside Manhattan's curb grid (NJ lots/driveways, Hudson piers, Cruise Terminal & Bus Terminal roofs).
  // want codes: 10 = general lot/driveway car, 11 = used car lot, 12 = warehouse/export, 13 = Pier 55 box truck (VK_TRUCK), 14 = Bus Terminal coach (VK_BUS).
  static void extraSpots(std::vector<Spot> &out) {
    // 1. Cruise Terminal Roof (Pier 50, H = 9.0)
    {
      const float X0 = -694, X1 = -492, H = 9;
      Rng r(505);
      for (float z : {-300.f, -285.f, -262.f, -247.f})
        for (float x = X0 + 14; x < X1 - 6; x += 3.1f) {
          if (x > -645 && x < -628 && z > -290 && z < -255) continue;
          if (x < -570 && x > -592 && z > -250) continue;
          bool far_ = z == -300 || z == -262;
          if (r.chance(.26f)) out.push_back({{x + 1.55f, H, z}, far_ ? -PI / 2 : PI / 2, 10});
        }
    }
    // 2. Pier 55 Freight Shed (3 box trucks)
    for (int i = 0; i < 3; i++) out.push_back({{-505.f, CURB, -634.f - i * 11.f}, PI / 2, 13});
    // 3. Pier 38 Tow Pound
    {
      Rng r(3801);
      for (float z : {627.f, 641.f, 655.f, 669.f})
        for (float x = -622; x < (z > 641 ? -512 : -490); x += 3.25f)
          if (r.chance(.50f) && (z != 641 || x < -520)) out.push_back({{x, CURB, z}, r.chance(.5f) ? PI / 2 : -PI / 2, 10});
    }
    // 4. Port Authority Bus Terminal Roof (3 motor coaches)
    for (int i = 0; i < 4; i++)
      if (i != 2) out.push_back({{205.f + i * 4.5f, CURB + 13.4f, 510.6f}, i == 3 ? PI / 2 : -PI / 2, 14});
    // 5. NJ Export Terminal (16 cars)
    {
      Rng r(4);
      for (int i = 0; i < 16; i++)
        out.push_back({{-1258.f + (i % 8) * 3.2f, NJ_LOW, 590.f + (i / 8) * 16.f}, i & 1 ? PI / 2 : -PI / 2, 12});
    }
    // 6. NJ Waterfront / Dirt Barge Bank (7 cars)
    {
      Rng r(9);
      for (int i = 0; i < 7; i++) out.push_back({{-1286.f, NJ_LOW + .01f, 40.f + i * 6.f}, r.chance(.5f) ? 0.f : PI, 10});
    }
    // 6b. Palisade Airfield Visitor Lot, Airpark Industrial District, Quarry Yard & South Port Refinery Wharf
    {
      const float py = NJ_Y + CURB + .02f;
      // Palisade Airfield visitor lot (stalls at z = -280 and -256)
      for (int i = 0; i < 4; i++) out.push_back({{-2208.f + i * 10.8f, NJ_Y + .08f, -280.f}, PI * .5f, 10});
      for (int i = 0; i < 3; i++) out.push_back({{-2204.f + i * 14.4f, NJ_Y + .08f, -256.f}, -PI * .5f, 10});
      // Airpark East Cargo & Foundry loading aprons (box trucks + industrial vehicles)
      for (float z : {-318.f, -282.f, -6.f, 16.f, 470.f, 595.f}) out.push_back({{-2106.f, py, z}, 0.f, 13});
      for (float z : {-342.f, -180.f, 115.f, 250.f, 355.f, 750.f}) out.push_back({{-2106.f, py, z}, PI, 12});
      // South Airpark Logistics & Salvage aprons
      for (float z : {120.f, 290.f, 640.f}) out.push_back({{-2182.f, py, z}, PI, 13});
      for (float z : {360.f, 455.f, 745.f}) out.push_back({{-2246.f, py, z}, 0.f, 12});
      // Quarry Operations & Aggregate Yard
      for (float z : {595.f, 645.f}) out.push_back({{-1464.f, py, z}, PI, 13});
      out.push_back({{-1464.f, py, 680.f}, PI, 12});
      // South Port Oil Refinery Wharf
      out.push_back({{-1260.f, NJ_LOW + .02f, 846.f}, 0.f, 13});
      out.push_back({{-1248.f, NJ_LOW + .02f, 874.f}, PI, 13});
      out.push_back({{-1214.f, NJ_LOW + .02f, 874.f}, PI, 12});
    }
    // 7. Palisade Heights (NJ) car parks, motel, and residential driveways
    auto addCarPark = [&](Rect b, float y, float full, int seed, int want, std::initializer_list<float> rowsZ) {
      Rng r(seed);
      for (float rz : rowsZ)
        for (float x = b.x0 + 2; x < b.x1 - 4.6f; x += 3.15f) {
          bool has = r.chance(full);
          bool rev = r.chance(.5f);
          if (has) out.push_back({{x + 1.55f, y + .03f, rz}, rev ? PI / 2 : -PI / 2, want});
        }
    };
    auto addHomes = [&](Rect b, int id, int faces = 15) {
      const float D = 34, WK = 3.4f, y = NJ_Y + CURB;
      int n = 0;
      auto row = [&](float a, float c, vec3 o, vec3 d, float yaw) {
        int k = std::max(1, (int)((c - a) / 13.2f));
        float w = (c - a) / k;
        for (int i = 0; i < k; i++) {
          vec3 p = o + d * (a + (i + .5f) * w);
          int sd = id * 100 + n++;
          Rng r(sd * 31 + 7);
          float set = r.r(4.5f, 6.5f);
          (void)r.r(.8f, 1.15f);
          if (r.chance(.42f)) {
            vec3 q = xform(mAt(p, yaw), {-set - r.r(1, 6), .075f, -w * .5f + 1.7f});
            out.push_back({q, yaw + (r.chance(.8f) ? 0.f : PI), 10});
          }
        }
      };
      float x0 = b.x0 + WK, x1 = b.x1 - WK, z0 = b.z0 + WK, z1 = b.z1 - WK;
      if (faces & 1) row(x0, x1, {0, y, z0}, {1, 0, 0}, -PI / 2);
      if (faces & 2) row(x0, x1, {0, y, z1}, {1, 0, 0}, PI / 2);
      float a = z0 + (faces & 1 ? D : 0), c = z1 - (faces & 2 ? D : 0);
      if (faces & 4) row(a, c, {x0, y, 0}, {0, 0, 1}, PI);
      if (faces & 8) row(a, c, {x1, y, 0}, {0, 0, 1}, 0);
    };
    const float Y = NJ_Y, HW = NJ_HW, xe = NjLand::CX0, ZN = NJ_ST[0] - HW, ZS = NJ_ST[9] + HW, y = Y + CURB;
    struct Bk {
      int c, k;
      Rect r;
    };
    std::vector<Bk> bk;
    for (int k = 0; k < 9; k++) {
      float a = NJ_ST[k] + HW, b = NJ_ST[k + 1] - HW;
      bk.push_back({0, k, {NJ_AV[1] + HW, NJ_AV[0] - HW, k == 2 ? BR_Z + TOLL_HW : a, k == 1 ? BR_Z - TOLL_HW : b}});
      bk.push_back({1, k, {NJ_AV[2] + HW, NJ_AV[1] - HW, a, b}});
      bk.push_back({2,
                    k,
                    {-1960, NJ_AV[2] - HW,
                     k == 0   ? ZN
                     : k == 2 ? BR_Z + 8
                     : k == 1 ? NJ_ST[1]
                     : k == 8 ? NJ_ST[8] + HW
                              : NJ_ST[k],
                     k == 1   ? BR_Z - 8
                     : k == 7 ? NJ_ST[8] - HW
                     : k == 8 ? NJ_ST[9] - HW
                              : NJ_ST[k + 1]}});
      bk.push_back({3,
                    k,
                    {NJ_AV[0] + HW, xe,
                     k == 0   ? ZN
                     : k == 2 ? BR_Z + BR_HW
                     : k == 4 ? NJ_ST[4] + 5
                     : k == 8 ? NJ_ST[8] + HW
                              : NJ_ST[k],
                     k == 1   ? BR_Z - BR_HW
                     : k == 3 ? NJ_ST[4] - 5
                     : k == 7 ? NJ_ST[8] - HW
                     : k == 8 ? ZS
                              : NJ_ST[k + 1]}});
    }
    for (auto &q : bk) {
      const Rect &b = q.r;
      int id = q.c * 10 + q.k;
      switch (id) {
        case 1: {
          vec3 mc{b.x0 + 40, y, b.z0 + 24};
          Rng r(88);
          for (float x = mc.x - 24; x < mc.x + 24; x += 3.2f)
            if (r.chance(.4f)) out.push_back({{x, y + .025f, mc.z + 6}, PI / 2, 10});
          addHomes({b.x0, b.x0 + 76, b.z0 + 62, b.z1}, id, 4 | 8);
          addHomes({b.x0 + 78, b.x1, b.z0, b.z0 + 42}, id + 50, 1);
          break;
        }
        case 2:
          addCarPark({b.x0 + 4, b.x1 - 4, b.z0 + 4, b.z1 - 50}, y, .35f, 7, 10, {b.z0 + 40, b.z0 + 54});
          addHomes({b.x0, b.x1, b.z1 - 45, b.z1}, id, 2);
          break;
        case 5:
          addHomes({b.x0 + 48, b.x1, b.z0 + 60, b.z1}, id, 2 | 8);
          addHomes({b.x0, b.x0 + 62, b.z0, b.z0 + 60}, id + 50, 1);
          break;
        case 7:
          break;
        case 11:
          addCarPark({b.x0 + 4, b.x1 - 4, b.z0 + 28, b.z1 - 4}, y, .40f, 11, 10, {b.z0 + 44, b.z0 + 56, b.z0 + 74, b.z0 + 86, b.z0 + 104, b.z0 + 116});
          break;
        case 12:
          addCarPark({b.x0 + 24, b.x1 - 24, b.z0 + 4, b.z1 - 24}, y, .45f, 12, 10, {b.z0 + 20, b.z0 + 34, b.z0 + 58, b.z0 + 72});
          break;
        case 14:
          addHomes({b.x0 + 66, b.x1, b.z0, b.z0 + 60}, id, 1);
          addHomes({b.x0, b.x1 - 62, b.z0 + 80, b.z1}, id + 50, 2);
          break;
        case 15:
          addHomes({b.x0 + 48, b.x1, b.z0, b.z1}, id, 1 | 2 | 8);
          break;
        case 17:
          addCarPark({b.x0 + 4, b.x0 + 80, b.z0 + 34, b.z1 - 4}, y, .30f, 19, 10, {b.z0 + 46, b.z0 + 60});
          addCarPark({b.x1 - 78, b.x1 - 4, b.z0 + 4, b.z1 - 4}, y, .58f, 20, 11, {b.z0 + 60, b.z0 + 74, b.z0 + 88, b.z0 + 102});
          break;
        case 18:
          addCarPark({b.x0 + 4, b.x1 - 4, b.z0 + 60, b.z0 + 84}, y, .40f, 18, 12, {b.z0 + 66, b.z0 + 78});
          addHomes({b.x0, b.x1, b.z1 - 42, b.z1}, id, 2);
          break;
        default:
          if (q.c == 2) {
            addHomes({b.x0, b.x1, b.z0, b.z1}, id, 8);
            if (q.k != 2 && q.k != 3) addHomes({-1960, -1826, b.z0, b.z1}, id + 50, 8);
          } else if (q.c != 3)
            addHomes(b, id);
      }
    }
    // 8. Northern NJ plateau home driveways (Crestview Av & North Bluff Rd)
    const float znBand[3] = {NJ_ST_N[1], NJ_ST_N[0], NJ_ST[0]};
    for (int k = 0; k < 2; k++) {
      float za = znBand[k] + HW, zb = znBand[k + 1] - HW;
      if (k == 1)
        addHomes({NJ_AV[1] + HW, NJ_AV[1] + HW + 62, za, zb}, 60 + k, 4 | 1 | 2);
      else
        addHomes({NJ_AV[1] + HW, NJ_AV[0] - HW, za, zb}, 62 + k);
      addHomes({NJ_AV[2] + HW, NJ_AV[1] - HW, za, zb}, 64 + k);
      addHomes({-1960, NJ_AV[2] - HW, za, zb}, 66 + k, 8);
    }
    // Visitor bays flank the drive-through aisle of each resort garage.
    for (int j = 0; j < CasinoCity::NZ; ++j)
      for (int i = 0; i < CasinoCity::NX; ++i) {
        auto b = CasinoCity::lot(i,j);
        if (b.use != CasinoCity::Garage) continue;
        for (float d : {-29.f, 29.f})
          addCarPark({b.cx()+d-20, b.cx()+d+20, b.z0, b.z1}, y, .38f, 290 + i*10 + j + int(d), 10, {b.cz()-44, b.cz()+44});
      }
  }
