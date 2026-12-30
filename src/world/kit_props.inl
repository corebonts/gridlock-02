  // ---- collision ----
  int solid(SolidType t, vec3 c, vec3 h, float yaw, float y0, float ya, float yb, int surf, bool thin = false) {
    Solid s;
    s.t = t;
    s.cx = c.x;
    s.cz = c.z;
    s.hx = h.x;
    s.hz = h.z;
    s.cs = cosf(yaw);
    s.sn = sinf(yaw);
    s.y0 = y0;
    s.ya = ya;
    s.yb = yb;
    s.surf = surf;
    s.thin = thin;
    float w = 2 * h.x, H = yb - ya;
    s.R = t == SOL_QUARTER ? (w * w + H * H) / (2 * H) : 0;
    sol.push_back(s);
    return (int)sol.size() - 1;
  }
  int solidBox(vec3 lo, vec3 hi, int surf, bool thin = false) {
    vec3 c = (lo + hi) * .5f;
    return solid(SOL_BOX, c, (hi - lo) * .5f, 0, lo.y, hi.y, hi.y, surf, thin);
  }
  // Prism over a convex outline on the map (x, z), any winding, up to six corners.
  int solidPoly(const Poly &p, float y0, float y1, int surf, bool thin = false) {
    vec2 lo{1e9f, 1e9f}, hi{-1e9f, -1e9f};
    for (vec2 q : p) {
      lo = {std::min(lo.x, q.x), std::min(lo.y, q.y)};
      hi = {std::max(hi.x, q.x), std::max(hi.y, q.y)};
    }
    vec2 c = (lo + hi) * .5f;
    int i = solid(SOL_POLY, {c.x, 0, c.y}, {(hi.x - lo.x) * .5f, 0, (hi.y - lo.y) * .5f}, 0, y0, y1, y1, surf, thin);
    Solid &s = sol[i];
    s.np = std::min(6, (int)p.size());
    bool rev = polyArea(p) < 0;
    for (int k = 0; k < s.np; k++) s.pt[k] = p[rev ? s.np - 1 - k : k] - c;
    return i;
  }
  // While a tile is being built only its own solids and the land exist.
  Ground ground(float x, float z, float yMax) const {
    float ty = terrainY(x, z);
    if (inTunnelOpenCut(x, z) || (ty > yMax && inUnderRiverTunnel({x, yMax, z}))) ty = -1e9f;
    Ground g{ty, {0, 1, 0}, SF_ASPHALT, -1};
    for (size_t i = 0; i < sol.size(); i++) {
      const Solid &s = sol[i];
      float u, v;
      if (!s.local(x, z, u, v)) continue;
      float y = s.top(u);
      if (y <= yMax && y > g.y) {
        g.y = y;
        g.surf = s.surf;
        g.id = (int)i;
      }
    }
    return g;
  }
  Rail &rail(std::vector<vec3> p, int surf, const char *name, bool closed = false) {
    Rail r;
    r.p = std::move(p);
    r.surf = surf;
    r.name = name;
    r.closed = closed;
    r.finish();
    rails.push_back(r);
    return rails.back();
  }

  void edges() {  // work out which rails are the edge of a ledge, and how wide its top is
    for (Rail &q : rails) {
      vec3 d, c = q.at(q.total * .45f, &d), s = norm(cross(d, vec3{0, 1, 0}));
      float w[2] = {0, 0};
      for (int k = 0; k < 2; k++)
        for (float x = .06f; x < 3; x += .06f) {
          vec3 p = c + s * (k ? -x : x);
          if (fabsf(ground(p.x, p.z, c.y + .08f).y - c.y) > .09f) break;
          w[k] = x;
        }
      q.side = w[0] < .05f && w[1] < .05f ? 0 : w[0] > w[1] ? 1 : -1;
      float t = std::max(w[0], w[1]);
      q.in = t < 1.15f ? std::max(.3f, t * .5f + .06f) : .3f;
    }
  }
  // Lifts fixtures out of the pavement and drops the ones that ended up inside a wall, under a low deck or on top of their double.
  void settle() {
    std::vector<Prop> keep;
    for (Prop &q : props) {
      const float h = PROPS[q.kind].h;
      const bool tree = streetTree(q.kind) != nullptr, tall = tree || q.kind == PR_LAMP;
      bool bad = false;
      float u, v, y = (inUnderRiverTunnel(q.p) || inTunnelOpenCut(q.p.x, q.p.z)) ? -1e9f : terrainY(q.p.x, q.p.z);
      if (!PROPS[q.kind].noSettle) {
        for (const Solid &s : sol) {
          if (!s.local(q.p.x, q.p.z, u, v)) continue;
          float t = s.top(u);
          if (t < q.p.y + .35f)
            y = std::max(y, t);
          else if (s.y0 < q.p.y + .6f && t > q.p.y + .7f)
            bad = true;
          else if (tall && s.y0 > q.p.y + .8f && s.y0 < q.p.y + h - .3f)
            bad = true;
        }
        if (y > q.p.y + .02f && !tree) q.p.y = y;
      }
      for (const Prop &o : keep)
        if (o.kind == q.kind && len(o.p - q.p) < .4f) bad = true;
      if (!bad) keep.push_back(q);
    }
    props.swap(keep);
  }

  // ---- small building blocks ----
  MB mb() { return MB(&mesh); }
  void slab(vec3 lo, vec3 hi, Finish s, int surf, bool thin = false) {
    MB m = mb();
    m.st = s;
    m.bbox(lo, hi);
    solidBox(lo, hi, surf, thin);
  }
  // Axis-aligned ledge: chamfered block whose long top edges can be ground.
  void ledge(vec3 lo, vec3 hi, Finish s, int surf, const char *name, Finish cap, bool capMetal = true) {
    MB m = mb();
    m.st = s;
    m.bbox(lo, {hi.x, hi.y - .06f, hi.z});
    m.st = cap;
    m.bbox({lo.x - .03f, hi.y - .06f, lo.z - .03f}, {hi.x + .03f, hi.y, hi.z + .03f});
    solidBox(lo, hi, surf, hi.y - lo.y < 1.2f);
    int e = capMetal ? SF_METAL : SF_CONCRETE;
    float y = hi.y;
    if (hi.x - lo.x >= hi.z - lo.z) {
      rail({{lo.x, y, lo.z}, {hi.x, y, lo.z}}, e, name);
      rail({{lo.x, y, hi.z}, {hi.x, y, hi.z}}, e, name);
    } else {
      rail({{lo.x, y, lo.z}, {lo.x, y, hi.z}}, e, name);
      rail({{hi.x, y, lo.z}, {hi.x, y, hi.z}}, e, name);
    }
  }
  void pipeRail(vec3 a, vec3 b, float r, Finish s, const char *name, float postEvery, bool square = false) {
    MB m = mb();
    m.st = s;
    vec3 d = norm(b - a);
    if (square) {
      mat4 X = mTrans((a + b) * .5f - vec3{0, r, 0}) * mQuat(qbasis(d, {0, 1, 0}));
      m.X = X;
      m.box({0, 0, 0}, {len(b - a) * .5f, r, r * 1.2f});
      m.X = mat4();
    } else {
      m.cyl(a - vec3{0, r, 0}, b - vec3{0, r, 0}, r, r, 10);
      m.ball(a - vec3{0, r, 0}, {r, r, r}, 10, 6);
      m.ball(b - vec3{0, r, 0}, {r, r, r}, 10, 6);
    }
    int n = std::max(1, (int)(len(b - a) / postEvery));
    for (int i = 0; i <= n; i++) {
      vec3 q = lerp(a + d * .15f, b - d * .15f, (float)i / n);
      float gy = ground(q.x, q.z, q.y - .1f).y;
      m.cyl({q.x, gy, q.z}, {q.x, q.y - r, q.z}, r * .85f, r * .85f, 8, false);
      m.cyl({q.x, gy, q.z}, {q.x, gy + .015f, q.z}, r * 2.4f, r * 2.4f, 10);
    }
    rail({a, b}, SF_METAL, name);
  }
  void sign(vec3 a, vec3 r, vec3 u, vec4 uv, float emis = 0, vec3 tint = {1, 1, 1}, bool opaque = false) {
    MB m = mb();
    m.st = S(tint, M_SIGN, .55f, emis, opaque ? 1 : 0);
    m.quadUV(a, a + r, a + r + u, a + u, uv);
  }

  // A fixture that can be hit: drawn as an instance of its prototype. y is the ground it stands on.
  void prop(int kind, vec3 p, float yaw = 0) {
    if (!PROPS[kind].noSettle && underDeck(p, PROPS[kind].h)) return;
    Prop q;
    q.kind = kind;
    q.p = p;
    q.yaw = yaw;
    props.push_back(q);
  }
  // Tiles modular prop panels along (a -> b) with spacing step; panels face along (b - a) + yawOff.
  void tileRun(int kind, vec3 a, vec3 b, float step, float yawOff = 0) {
    vec3 d = b - a;
    float L = len(flat(d));
    if (L < .35f) return;
    float yaw = atan2f(d.z, d.x) + yawOff;
    int n = std::max(1, (int)ceilf(L / step - .05f));
    for (int i = 0; i < n; i++) {
      float t = (n == 1 || L < step) ? .5f : lerp((step * .5f) / L, 1.f - (step * .5f) / L, (float)i / (n - 1));
      prop(kind, lerp(a, b, clampf(t, 0, 1)), yaw);
    }
  }

  // ---- street furniture (local frame: +x forward, +z right, y up) ----
  // ---- shape helpers ----
  using Fuv = std::function<vec3(float, float)>;
  // Smooth surface sampled from f(u,v) over the unit square, normals from finite differences; r maps u,v to texture space.
  static void patch(MB &m, int nu, int nv, const Fuv &f, vec4 r = {0, 0, 1, 1}) {
    const float e = .01f;
    uint32_t b = (uint32_t)m.out->v.size();
    for (int j = 0; j <= nv; j++)
      for (int i = 0; i <= nu; i++) {
        float u = (float)i / nu, v = (float)j / nv;
        vec3 du = f(std::min(1.f, u + e), v) - f(std::max(0.f, u - e), v), dv = f(u, std::min(1.f, v + e)) - f(u, std::max(0.f, v - e));
        m.vert(f(u, v), cross(du * 50.f, dv * 50.f), {lerp(r.x, r.z, u), lerp(r.y, r.w, v)});
      }
    for (int j = 0; j < nv; j++)
      for (int i = 0; i < nu; i++) {
        uint32_t k = b + j * (nu + 1) + i;
        m.tri(k, k + 1, k + nu + 2);
        m.tri(k, k + nu + 2, k + nu + 1);
      }
  }
  // Revolved profile: p = (radius, height along d). Repeat a point to keep an edge hard.
  static void lathe(MB &m, vec3 c, vec3 d, const std::vector<vec2> &p, int seg) {
    vec3 u = fabsf(d.y) < .9f ? norm(cross(d, vec3{0, 1, 0})) : vec3{1, 0, 0}, w = cross(d, u);
    int n = (int)p.size();
    for (int j = 0; j + 1 < n; j++) {
      vec2 t = p[j + 1] - p[j];
      if (len(t) < 1e-5f) continue;
      auto nr = [&](int a, int b) {
        vec2 q = p[std::min(b, n - 1)] - p[std::max(a, 0)];
        if (len(q) < 1e-5f) q = t;
        return norm(vec2{q.y, -q.x});
      };
      bool h0 = j > 0 && len(p[j] - p[j - 1]) < 1e-5f, h1 = j + 2 < n && len(p[j + 2] - p[j + 1]) < 1e-5f;
      vec2 n0 = h0 ? norm(vec2{t.y, -t.x}) : nr(j - 1, j + 1), n1 = h1 ? norm(vec2{t.y, -t.x}) : nr(j, j + 2);
      uint32_t b = (uint32_t)m.out->v.size();
      for (int i = 0; i <= seg; i++) {
        float a = TAU * i / seg;
        vec3 q = u * cosf(a) + w * sinf(a);
        m.vert(c + q * p[j].x + d * p[j].y, q * n0.x + d * n0.y, {a * p[j].x, p[j].y});
        m.vert(c + q * p[j + 1].x + d * p[j + 1].y, q * n1.x + d * n1.y, {a * p[j].x, p[j + 1].y});
      }
      for (int i = 0; i < seg; i++) {
        uint32_t k = b + i * 2;
        m.tri(k, k + 1, k + 3);
        m.tri(k, k + 3, k + 2);
      }
    }
  }
  static void decal(MB &m, vec3 a, vec3 r, vec3 u, vec4 uv, float emis = 0, vec3 tint = {1, 1, 1}) {
    m.st = S(tint, M_SIGN, .55f, emis);
    m.quadUV(a, a + r, a + r + u, a + u, uv);
  }
  static float tab(const std::vector<vec2> &t, float x) {
    if (x <= t[0].x) return t[0].y;
    for (size_t i = 1; i < t.size(); i++)
      if (x <= t[i].x) return lerp(t[i - 1].y, t[i].y, (x - t[i - 1].x) / (t[i].x - t[i - 1].x));
    return t.back().y;
  }

  inline static vec4 tPolice, tTaxi, tPlate, tMail, tNews[4], tPay, tOneWay, tMetro, tBus, tAds[8], tTags[8], tPosters[12], tMural, tGraf, tGhost[3], tBoard,
      tHot, tWork, tMenu, tCabDoor, tPoliceDoor, tVan, tTruck, tBlade[8], tPole[2], tBanner, tBanner2, tDock, tSteel, tFlag, tDJ, tShuttle, tChalk[2], tCrown,
      tFresh, tMeter, tCD, tHydro;
  static vec3 mix3(unsigned a, unsigned b, float t) { return lerp(rgb(a), rgb(b), t); }
  static unsigned hex(vec3 c) { return (unsigned)(sat(c.x) * 255) << 16 | (unsigned)(sat(c.y) * 255) << 8 | (unsigned)(sat(c.z) * 255); }
  static void banded(Paint &p, const char *s, const char *font, float size, float x, float y, unsigned lo, unsigned hi, float maxW, float rot,
                     int n = 14) {  // lettering with a vertical colour fade
    for (int i = 0; i < n; i++) {
      float h = size * .95f, a = y - h * .5f + h * i / n;
      CGContextSaveGState(p.g);
      CGContextClipToRect(p.g, CGRectMake(0, i ? a : 0, p.w, i + 1 < n ? h / n + 1 : p.h));
      p.text(s, font, size, x, y, hex(mix3(lo, hi, (float)i / (n - 1))), maxW, 0, 0, 0, rot);
      CGContextRestoreGState(p.g);
    }
  }
  static void star(Paint &p, unsigned c, float x, float y, float r, int n = 5, float in = .42f, float rot = PI / 2) {
    std::vector<vec2> q;
    for (int i = 0; i < n * 2; i++) {
      float a = rot + PI * i / n, k = i & 1 ? r * in : r;
      q.push_back({x + cosf(a) * k, y + sinf(a) * k});
    }
    p.poly(c, q);
  }
  // Old wall paint: mortar lines show through and whole bricks have shed their colour. nx, ny = bricks across, courses up.
  static void weather(Paint &p, int nx, int ny, int seed, float amt) {
    Rng r(seed);
    float bw = p.w / nx, bh = p.h / ny;
    std::vector<vec4> sp;
    for (int i = 0; i < 26; i++) sp.push_back({r.r(0, (float)nx), r.r(0, (float)ny), r.r(3, 15), r.r(.3f, 1)});
    CGContextSaveGState(p.g);
    CGContextSetBlendMode(p.g, kCGBlendModeClear);
    for (int j = 0; j < ny; j++) {
      CGContextFillRect(p.g, CGRectMake(0, j * bh, p.w, 1.0f));
      float o = j & 1 ? .5f : 0;
      for (int i = -1; i < nx; i++) {
        float k = amt * .10f;
        for (auto &q : sp) {
          float dx = (i - q.x) * .55f, dy = (j - q.y) * .30f, d = sqrtf(dx * dx + dy * dy);
          if (d < q.z * .45f) k += amt * q.w * (1 - d / (q.z * .45f));
        }
        if (j < 5) k += .35f * amt;
        if (r.chance(k)) CGContextFillRect(p.g, CGRectMake((i + o) * bw, j * bh, bw * (r.chance(.3f) ? .5f : 1.f), bh));
      }
    }
    CGContextRestoreGState(p.g);
  }
  // Signs collected and packed tightly, tallest first, into whole sheets of the atlas. A painting function runs once to measure, once per sheet to paint, and
  // once more to hand out the UVs.
  struct Sheet {
    struct Item {
      int w, h, page, x, y;
    };
    static const int W = 2040;
    std::vector<Item> it;
    std::vector<int> high;
    std::vector<vec4> uv;
    size_t k = 0;
    int pass = -1;
    Paint *to = nullptr;
    vec4 add(int w, int h, const std::function<void(Paint &)> &fn) {
      if (pass < 0) {
        it.push_back({w, h, 0, 0, 0});
        return {};
      }
      const Item &i = it[k++];
      const float n = 1.f / Atlas::N;
      if (pass == (int)high.size()) {
        vec4 u = uv[i.page];
        return {u.x + i.x * n, u.y - i.y * n, u.x + (i.x + w - 1) * n, u.y - (i.y + h - 1) * n};
      }
      if (i.page == pass) {
        CGContextSaveGState(to->g);
        CGContextTranslateCTM(to->g, i.x, i.y);
        CGContextClipToRect(to->g, CGRectMake(0, 0, w, h));
        Paint p{to->g, (float)w, (float)h};
        fn(p);
        CGContextRestoreGState(to->g);
      }
      return {};
    }
    void layout(int first) {  // first: rows left on the atlas page in use
      std::vector<int> o(it.size());
      for (size_t i = 0; i < o.size(); i++) o[i] = (int)i;
      std::stable_sort(o.begin(), o.end(), [&](int a, int b) { return it[a].h > it[b].h; });
      std::vector<Item> shelf;
      high = {0};
      for (int i : o) {
        Item &q = it[i];
        Item *f = nullptr;
        for (auto &s : shelf)
          if (s.x + q.w <= W) {
            f = &s;
            break;
          }
        if (!f) {
          size_t p = 0;
          while (p < high.size() && high[p] + q.h > (p ? W : first)) p++;
          if (p == high.size()) high.push_back(0);
          shelf.push_back({0, q.h, (int)p, 0, high[p]});
          high[p] += q.h + 8;
          f = &shelf.back();
        }
        q.page = f->page;
        q.x = f->x;
        q.y = f->y;
        f->x += q.w + 8;
      }
    }
  };
  void pack(void (Kit::*paint)(Sheet &)) {
    Sheet s;
    (this->*paint)(s);
    s.layout(gAtlas.remainingY());
    s.uv.resize(s.high.size());
    for (size_t i = 0; i <= s.high.size(); i++) {
      s.pass = (int)i;
      s.k = 0;
      if (i == s.high.size())
        (this->*paint)(s);
      else if (s.high[i])
        s.uv[i] = gAtlas.add(Sheet::W, s.high[i] - 8, [&](Paint &p) {
          s.to = &p;
          (this->*paint)(s);
        });
    }
  }
  void paintProps() { pack(&Kit::props_); }
  void props_(Sheet &A) {
    tGhost[0] = A.add(1340, 560, [](Paint &p) {
      p.all(0xd9c79a);
      p.fill(0x1f3c4c, 0, 400, 1340, 160);
      p.fill(0xa8402c, 0, 388, 1340, 14);
      p.fill(0x1f3c4c, 0, 0, 1340, 84);
      p.text("HOROWITZ BROS.", F_ROCK, 130, 670, 480, 0xeedfb4, 1240);
      p.text("PICKLES", F_ROCK, 290, 800, 244, 0xa8402c, 980, 0, 0x4a1c14, 14);
      p.text("SOUR * HALF SOUR * KRAUT * SINCE 1911", F_COND, 50, 670, 42, 0xeedfb4, 1260);
      p.fill(0x7a5a30, 90, 120, 170, 230);
      for (int i = 0; i < 5; i++) p.fill(0x5a4020, 90 + i * 40.f, 120, 5, 230);
      p.fill(0x2a2a28, 84, 160, 182, 12);
      p.fill(0x2a2a28, 84, 300, 182, 12);
      for (int i = 0; i < 4; i++) p.disc(0x4c7a34, 115 + i * 40.f, 356, 17, 40);
      weather(p, 79, 94, 5, .30f);
    });
    tGhost[1] = A.add(1340, 560, [](Paint &p) {
      p.all(0x2f5a46);
      p.frame(0xe4d6a4, 22, 9);
      p.text("Knicker Seltzer", F_BRUSH, 210, 560, 400, 0xefe2b4, 960, 0, 0x12281e, 12);
      p.text("THE PEOPLE'S FIZZ", F_COPPER, 92, 550, 240, 0xe0a83c, 920);
      p.text("5c", F_ROCK, 160, 300, 112, 0xefe2b4, 300);
      p.text("AT ALL FOUNTAINS", F_COND, 58, 660, 112, 0xefe2b4, 480);
      p.fill(0x9cc4b8, 1120, 80, 120, 250);
      p.disc(0x9cc4b8, 1180, 330, 60, 50);
      p.fill(0xb8bcb8, 1160, 370, 40, 100);
      p.fill(0xb8bcb8, 1100, 440, 84, 22);
      p.fill(0xe0a83c, 1120, 140, 120, 96);
      p.text("KNICKER", F_COND, 32, 1180, 188, 0x12281e, 108);
      weather(p, 79, 94, 11, .34f);
    });
    tGhost[2] = A.add(1340, 560, [](Paint &p) {
      p.all(0xcfc2a2);
      p.fill(0x7a2a22, 0, 330, 1340, 230);
      p.text("J. KESSLER & SONS", F_COPPER, 150, 670, 446, 0xf0e2bc, 1240);
      p.text("TRUNKS", F_ROCK, 170, 370, 210, 0x26364a, 600);
      p.text("VALISES", F_ROCK, 170, 970, 210, 0x26364a, 600);
      p.text("REPAIRS WHILE YOU WAIT   *   TAKE ELEVATOR", F_COND, 58, 670, 66, 0x7a2a22, 1200);
      weather(p, 79, 94, 17, .30f);
    });
    tMural = A.add(1800, 520, [](Paint &p) {  // Block Party '02: skyline, sun and an elevated train
      for (int i = 0; i < 26; i++) {
        vec3 c = i < 13 ? mix3(0xf08a3c, 0xd8486a, i / 12.f) : mix3(0xd8486a, 0x2c2a6e, (i - 13) / 12.f);
        p.col(c);
        CGContextFillRect(p.g, CGRectMake(0, i * 20.f, 1800, 21));
      }
      for (int i = 0; i < 24; i++) {
        float a = PI * i / 24;
        p.poly(0xffc85a, {{900, 70}, {900 + cosf(a) * 1400, 70 + sinf(a) * 1400}, {900 + cosf(a + .065f) * 1400, 70 + sinf(a + .065f) * 1400}}, .22f);
      }
      p.disc(0xffd46a, 900, 130, 210);
      p.disc(0xffe9a8, 900, 130, 180);
      Rng r(9);
      for (int L = 0; L < 2; L++)
        for (int i = 0; i < 40; i++) {
          float x = i * 46.f - 20, h = L ? r.r(70, 190) : r.r(140, 270);
          p.fill(L ? 0x17122e : 0x46336e, x, 0, 47, h);
          if (i % 7 == 3) {
            p.fill(L ? 0x17122e : 0x46336e, x + 14, h, 18, 14);
            p.poly(L ? 0x17122e : 0x46336e, {{x + 10, h + 14}, {x + 36, h + 14}, {x + 23, h + 30}});
          }
          for (int k = 0; k < 15; k++)
            if (r.chance(L ? .5f : .25f)) p.fill(L ? 0xffd270 : 0xe89a7a, x + 7 + (k % 3) * 13, 78 + (k / 3) * 22.f, 6, 9);
        }
      p.fill(0x0e0b1c, 0, 46, 1800, 14);
      for (int i = 0; i < 26; i++) {
        p.fill(0x0e0b1c, i * 72.f, 0, 10, 50);
        p.line(0x0e0b1c, i * 72.f, 46, i * 72.f + 36, 14, 5);
        p.line(0x0e0b1c, i * 72.f + 72, 46, i * 72.f + 36, 14, 5);
      }
      for (int i = 0; i < 6; i++) {
        float x = 120 + i * 262.f;
        p.fill(0xb9bfc4, x, 60, 254, 62);
        p.fill(0x8a9096, x, 60, 254, 10);
        for (int k = 0; k < 7; k++) p.fill(k % 3 == 1 ? 0x5a6068 : 0xffe6a0, x + 12 + k * 34.f, 80, 24, 28);
        unsigned tc[] = {0x3ad0e8, 0xf23c78, 0x7ee04a, 0xf7d02c, 0xb070ff, 0xff7a2a};
        const char *tn[] = {"KROM", "ZEPH", "DUSK", "TRE", "RAD", "SK8"};
        p.text(tn[i], F_MARK, 62, x + 126, 88, tc[i], 150, 0, 0x14101e, 9, .04f);
      }
      p.text("BLOCK PARTY '02", F_FUTURA, 250, 912, 322, 0x120a26, 1660, 0, 0x120a26, 54, .02f);
      p.text("BLOCK PARTY '02", F_FUTURA, 250, 900, 336, 0xe5186f, 1660, 0, 0xe5186f, 34, .02f);
      banded(p, "BLOCK PARTY '02", F_FUTURA, 250, 900, 336, 0xffc030, 0xfffbe8, 1660, .02f);
      for (int i = 0; i < 9; i++) star(p, 0xfff3c8, 110 + i * 200.f, i & 1 ? 486.f : 462.f, 13, 4, .22f);
      weather(p, 81, 34, 3, .05f);
    });
    tGraf = A.add(1700, 520, [](Paint &p) {  // the park wall: a crew piece, a rat on a board and a boombox
      for (int i = 0; i < 26; i++) {
        p.col(mix3(0x183a5c, 0x2fa0a8, i / 25.f));
        CGContextFillRect(p.g, CGRectMake(0, i * 20.f, 1700, 21));
      }
      Rng r(23);
      for (int i = 0; i < 40; i++) {
        float x = r.r(0, 1700), y = r.r(330, 520);
        p.disc(0x7ad8d0, x, y, r.r(20, 70), -1, .35f);
      }
      for (int i = 0; i < 30; i++) p.disc(0xf6f1dc, i * 58.f + r.r(-14, 14), r.r(12, 46), r.r(34, 62));
      for (int i = 0; i < 60; i++) p.disc(i & 1 ? 0xf7d02c : 0xf23c78, r.r(0, 1700), r.r(60, 520), r.r(3, 8));
      for (int i = 0; i < 7; i++) star(p, 0xfff6d0, r.r(60, 1640), r.r(420, 500), r.r(12, 24), 4, .25f);
      const char *L[] = {"O", "R", "C", "H", "A", "R", "D"};
      float lx = 460;
      float rot[] = {.10f, -.06f, .07f, -.05f, .04f, -.08f, .09f};
      for (int pass = 0; pass < 4; pass++)
        for (int i = 0; i < 7; i++) {
          float x = lx + i * 142.f, y = 292 + (i & 1 ? 20.f : -10.f);
          if (pass == 0) {
            for (int k = 10; k >= 0; k--) p.text(L[i], F_FUTURA, 330, x + 5 * k, y - 5 * k, 0x14102c, 230, 0, 0x14102c, 46, rot[i]);
          }
          if (pass == 1) p.text(L[i], F_FUTURA, 330, x, y, 0xfff6e0, 230, 0, 0xfff6e0, 40, rot[i]);
          if (pass == 2) p.text(L[i], F_FUTURA, 330, x, y, 0x5a1470, 230, 0, 0x5a1470, 26, rot[i]);
          if (pass == 3) {
            banded(p, L[i], F_FUTURA, 330, x, y, 0xf2288a, 0xffd63a, 230, rot[i], 12);
            p.disc(0xfffbe8, x - 38, y + 84, 16, 9, .9f);
          }
        }
      // boombox, right
      float bx = 1470, by = 60;
      p.fill(0x14102c, bx - 12, by - 12, 224, 194);
      p.fill(0xd8dde2, bx, by, 200, 150);
      p.fill(0x8f979e, bx, by + 108, 200, 42);
      for (float q : {48.f, 152.f}) {
        p.disc(0x14102c, bx + q, by + 54, 42);
        p.disc(0xf23c78, bx + q, by + 54, 32);
        p.disc(0x14102c, bx + q, by + 54, 17);
        p.disc(0xf7d02c, bx + q, by + 54, 7);
      }
      p.fill(0x14102c, bx + 76, by + 112, 48, 32);
      p.fill(0x7ee04a, bx + 82, by + 118, 36, 20);
      p.line(0x14102c, bx + 20, by + 164, bx + 20, by + 206, 14);
      p.line(0x14102c, bx + 180, by + 164, bx + 180, by + 206, 14);
      p.line(0x14102c, bx + 20, by + 206, bx + 180, by + 206, 14);
      for (int i = 0; i < 3; i++) p.ring(0xfff6e0, bx - 40 - i * 4.f, by + 60, 20 + i * 18.f, 5);
      // rat pushing a skateboard, left
      p.line(0x14102c, 60, 86, 330, 86, 20);
      p.line(0xf7d02c, 62, 88, 328, 88, 10);
      for (float q : {105.f, 285.f}) {
        p.disc(0x14102c, q, 66, 20);
        p.disc(0xff7a2a, q, 66, 12);
      }
      for (float w : {1.f, 0.f}) {
        unsigned c = w > 0 ? 0x14102c : 0x9a8f98;
        float e = w * 9;
        p.line(w > 0 ? 0x14102c : 0xe89ab0, 110, 150, 30, 210, 10 + e);
        p.line(w > 0 ? 0x14102c : 0xe89ab0, 30, 210, 46, 270, 9 + e);
        p.disc(c, 180, 170, 74 + e, 62 + e);
        p.disc(c, 258, 250, 52 + e, 44 + e);
        p.poly(c, {{250, 210 - e}, {346 + e * 1.6f, 236}, {262, 290 + e}});
        p.disc(c, 222, 306, 28 + e);
        p.disc(c, 286, 306, 22 + e);
        p.line(c, 150, 120, 140, 96, 22 + e);
        p.line(c, 216, 122, 226, 96, 22 + e);
        p.line(c, 226, 190, 300, 170, 16 + e);
      }
      p.disc(0xe89ab0, 222, 306, 16);
      p.disc(0xffffff, 278, 262, 13);
      p.disc(0x14102c, 283, 262, 7);
      p.disc(0xf23c78, 346, 238, 9);
      p.poly(0xd8301f, {{206, 284}, {300, 292}, {292, 330}, {226, 326}});
      p.poly(0xd8301f, {{290, 292}, {346, 288}, {344, 300}, {292, 304}});
      p.text("NYC", F_IMPACT, 26, 252, 309, 0xffffff, 60, 0, 0, 0, .05f);
      weather(p, 79, 34, 8, .04f);
    });
    tGate = A.add(256, 256, [](Paint &p) {
      CGContextScaleCTM(p.g, .5f, .5f);
      p.w = p.h = 512;
      p.all(0x8a8f92);
      for (int i = 0; i < 32; i++) {
        p.fill(0x5d6265, 0, i * 16.f, 512, 4);
        p.fill(0xa8adb0, 0, i * 16.f + 10, 512, 3);
      }
      p.text("zeph was here", F_CHALK, 56, 250, 70, 0x2a4a9a, 300, 0, 0, 0, -.04f);
    });
    tBus = A.add(300, 460, [](Paint &p) {
      p.all(0x12121c);
      p.fill(0xe8481f, 0, 0, 300, 460);
      p.disc(0xffc93a, 150, 270, 118);
      p.fill(0x22222c, 104, 190, 92, 168);
      p.fill(0x8fd0c8, 114, 278, 72, 66);
      for (int r = 0; r < 4; r++)
        for (int c = 0; c < 3; c++) p.fill(0xdadada, 116 + c * 25.f, 252 - r * 16.f, 19, 10);
      p.text("FLIP IT.", F_FUTURA, 72, 150, 420, 0xffffff, 270);
      p.text("NOW WITH 32 RINGTONES", F_HELV, 24, 150, 60, 0xffffff, 270);
      p.text("borough wireless", F_HELV, 24, 150, 26, 0x22222c, 270);
    });
    struct Bl {
      const char *s;
      unsigned bg, fg, ed;
      const char *f;
    } bl[] = {{"RECORDS", 0x16161c, 0xf5a21c, 0xd8301f, F_FUTURA}, {"PIZZA", 0xc21d1d, 0xffffff, 0x1a7a3c, F_IMPACT},
              {"LIQUORS", 0x40101c, 0xffe27a, 0xff4060, F_ROCK},   {"HOTEL", 0x14305c, 0xffffff, 0x60c0ff, F_COPPER},
              {"TATTOO", 0x101010, 0xff3a30, 0xd8d8d8, F_COPPER},  {"DONUTS", 0xf4f0e4, 0xd8306a, 0xf28a30, F_ROCK},
              {"PARKING", 0x1a7a3c, 0xffffff, 0xf5c518, F_COND},   {"COMICS", 0x1f3f9a, 0xffe04a, 0xd8301f, F_IMPACT}};
    for (int i = 0; i < 8; i++)
      tBlade[i] = A.add(130, 460, [&](Paint &p) {
        p.all(bl[i].bg);
        p.frame(bl[i].ed, 9, 7);
        int n = (int)strlen(bl[i].s);
        float st = 410.f / n;
        for (int k = 0; k < n; k++) {
          char b[2] = {bl[i].s[k], 0};
          p.text(b, bl[i].f, std::min(st * 1.12f, 84.f), 65, 435 - st * (k + .5f), bl[i].fg, 92);
        }
      });
    for (int i = 0; i < 2; i++)
      tPole[i] = A.add(170, 460, [&](Paint &p) {
        p.all(i ? 0x2b1d4a : 0xe5186f);
        p.disc(i ? 0xf26430 : 0xffc93a, 85, 250, 74);
        star(p, 0xfff6e0, 85, 250, 54);
        p.text("BLOCK", F_FUTURA, 60, 85, 408, 0xffffff, 146);
        p.text("PARTY", F_FUTURA, 60, 85, 356, 0xffffff, 146);
        p.text("OCT 12", F_IMPACT, 50, 85, 120, 0xffe04a, 140);
        p.text("W 47TH ST.", F_COND, 30, 85, 66, 0xffffff, 146);
        p.fill(0xffffff, 12, 24, 146, 5);
      });
    tDock = A.add(512, 460, [](Paint &p) {
      p.all(0x3a5a4c);
      for (int i = 0; i < 24; i++) {
        p.fill(0x243a30, 0, i * 19.2f, 512, 4);
        p.fill(0x557a68, 0, i * 19.2f + 12, 512, 3);
      }
      p.text("NO PARKING", F_COND, 80, 256, 380, 0xf4efe0, 440);
      p.text("LOADING ZONE", F_COND, 52, 256, 318, 0xf4efe0, 440);
      p.text("DUSK", F_IMPACT, 190, 250, 160, 0xb070ff, 420, 0, 0x180830, 24, -.06f);
    });
    tSteel = A.add(200, 460, [](Paint &p) {
      p.all(0x4a5f6a);
      p.frame(0x33444e, 6, 8);
      p.fill(0x3b4e58, 26, 250, 148, 170);
      p.fill(0x3b4e58, 26, 40, 148, 180);
      p.disc(0xc9ccd0, 172, 226, 9);
      p.fill(0xd8d4c8, 60, 330, 78, 54);
      p.text("NO", F_COND, 24, 99, 370, 0xb3141b, 70);
      p.text("MENUS", F_COND, 22, 99, 345, 0xb3141b, 70);
      p.text("ZEPH", F_CHALK, 58, 96, 140, 0xf0f0f0, 150, 0, 0, 0, .1f);
    });
    struct Ad {
      const char *a, *b, *c;
      unsigned bg, f1, f2;
      const char *fn;
    } ads[] = {{"1000 HOURS FREE", "GET ONLINE!", "blazing 56K dial-up", 0x1846a0, 0xffe04a, 0xffffff, F_FUTURA},
               {"MP3 PLAYER", "64 MEGABYTES", "holds almost 20 songs", 0xf2f2ee, 0xd8301f, 0x222222, F_HELV},
               {"BLOCK PARTY", "SAT OCT 12 2002", "DJs - skate jam - open hydrant", 0xe85d22, 0xfff3d0, 0x181818, F_IMPACT},
               {"FRESH KICKS", "NINTH AVE.", "fat laces included", 0x1b1b1b, 0xf5c518, 0xffffff, F_IMPACT},
               {"DVD IS HERE", "BE KIND, REWIND", "(still renting VHS)", 0x6a1b7a, 0x7df0d0, 0xffffff, F_ROCK},
               {"MANGO SODA", "ICE COLD", "50c", 0xf4a51c, 0xb3141b, 0xffffff, F_BRUSH},
               {"DOG DAYS", "SUMMER MIXTAPE", "vol. 6 out now", 0xb3141b, 0xffffff, 0xf5c518, F_FUTURA},
               {"LUCKY LOTTO", "$14 MILLION", "hey, you never know", 0x0d6b3a, 0xffe04a, 0xffffff, F_COPPER}};
    for (int i = 0; i < 8; i++)
      tAds[i] = A.add(500, 242, [&](Paint &p) {
        Ad &q = ads[i];
        CGContextScaleCTM(p.g, 500 / 620.f, 242 / 300.f);
        p.w = 620;
        p.h = 300;
        p.all(q.bg);
        if (i % 3 == 0) p.disc(q.f1, 520, 210, 120, 120, .18f);
        if (i % 3 == 1)
          for (int k = -4; k < 12; k++) p.line(q.f1, k * 70.f, 0, k * 70.f + 160, 300, 3);
        if (i % 3 == 2)
          for (int k = 0; k < 18; k++) {
            float a = TAU * k / 18;
            p.poly(q.f1, {{310, 150}, {310 + cosf(a) * 500, 150 + sinf(a) * 500}, {310 + cosf(a + .14f) * 500, 150 + sinf(a + .14f) * 500}}, .16f);
          }
        p.text(q.a, q.fn, 110, 310, 196, q.f1, 570, 0, 0x101010, 8);
        p.text(q.b, F_COND, 58, 310, 104, q.f2, 540);
        p.text(q.c, F_HELV, 30, 310, 42, q.f2, 540);
      });
    const char *po[][3] = {{"LOST CAT", "answers to 'Switch'", "555-0142"},
                           {"DRUM & BASS", "FRIDAYS @ THE LOFT", "$5 b4 11"},
                           {"GUITAR", "LESSONS", "555-0117"},
                           {"MOVING?", "MAN w/ VAN", "555-0199"},
                           {"OPEN MIC", "TUES 9PM", "BASEMENT"},
                           {"SKATE JAM", "SAT NOON", "THE BLOCK"},
                           {"ROOM 4 RENT", "NO PETS NO DRUMS", "555-0171"},
                           {"PUNK MATINEE", "4 BANDS  ALL AGES", "SUN 3PM $6"},
                           {"DJ KROM", "ALL VINYL SET", "BLOCK PARTY '02"},
                           {"BREAK BATTLE", "2 V 2  CASH PRIZE", "ST. ANN'S GYM"},
                           {"MIXTAPE 6", "DOG DAYS", "OUT NOW"},
                           {"PSYCHIC", "$5 SPECIAL", "WALK IN"}};
    unsigned pc[] = {0xf4f0e2, 0x20d08a, 0xf0e060, 0xf08a5a, 0x9ac0f0, 0xf05a78, 0xe8e0d0, 0xf0f0f0, 0xf7b32b, 0x7ee0d0, 0xd8301f, 0xc8a0f0};
    for (int i = 0; i < 12; i++)
      tPosters[i] = A.add(180, 250, [&](Paint &p) {
        p.all(pc[i]);
        p.text(po[i][0], F_IMPACT, 60, 90, 215, 0x141414, 164);
        p.fill(0x141414, 14, 84, 152, 100);
        unsigned c = pc[i];
        if (i == 0) {
          p.disc(c, 90, 126, 32, 26);
          p.poly(c, {{60, 140}, {64, 172}, {82, 148}});
          p.poly(c, {{120, 140}, {116, 172}, {98, 148}});
          p.disc(0x141414, 78, 130, 5);
          p.disc(0x141414, 102, 130, 5);
        } else if (i % 4 == 1) {
          for (int k = 0; k < 9; k++) p.fill(c, 24 + k * 15.f, 94, 10, 18 + 60 * fabsf(sinf(k * 1.7f + i)));
        } else if (i % 4 == 2) {
          p.disc(c, 90, 134, 42);
          p.disc(0x141414, 90, 134, 15);
          p.disc(c, 90, 134, 4);
          for (int k = 0; k < 3; k++) p.ring(0x141414, 90, 134, 21 + k * 6.f, 1.5f);
        } else if (i % 4 == 3)
          star(p, c, 90, 132, 46, 7, .5f);
        else if (i == 5 || i == 9) {
          p.line(c, 40, 120, 140, 120, 9);
          p.disc(c, 58, 106, 9);
          p.disc(c, 122, 106, 9);
          star(p, c, 90, 152, 18);
        } else {
          p.fill(c, 40, 98, 100, 56);
          p.poly(c, {{30, 152}, {150, 152}, {90, 180}});
          p.fill(0x141414, 78, 98, 24, 36);
        }
        p.text(po[i][1], F_COND, 30, 90, 62, 0x141414, 160);
        p.text(po[i][2], F_COND, 34, 90, 28, 0x141414, 160);
      });
    tFlag = A.add(400, 210, [](Paint &p) {
      for (int i = 0; i < 13; i++) p.fill(i & 1 ? 0xf2efe6 : 0xa82432, 0, i * 210.f / 13, 400, 210.f / 13 + .5f);
      p.fill(0x26305c, 0, 6 * 210.f / 13, 160, 210);
      for (int j = 0; j < 9; j++)
        for (int i = 0; i < (j & 1 ? 5 : 6); i++) star(p, 0xf2efe6, 13 + i * 26.6f + (j & 1 ? 13.3f : 0), 6 * 210.f / 13 + 11 + j * 11.4f, 5);
    });
    for (int i = 0; i < 2; i++)
      tChalk[i] = A.add(520, 250, [&](Paint &p) {
        if (i == 0) {
          const char *n[] = {"1", "2", "3", "4", "5", "6", "7", "8"};
          vec2 q[] = {{0, 0}, {1, 0}, {2, .5f}, {2, -.5f}, {3, 0}, {4, .5f}, {4, -.5f}, {5, 0}};
          for (int k = 0; k < 8; k++) {
            float x = 14 + q[k].x * 78, y = 86 + q[k].y * 78;
            unsigned c = k % 3 == 0 ? 0xf7a8c0 : k % 3 == 1 ? 0xf4f0e0 : 0x9ad8f0;
            p.col(rgb(c));
            CGContextSetLineWidth(p.g, 7);
            CGContextStrokeRect(p.g, CGRectMake(x, y, 76, 76));
            p.text(n[k], F_CHALK, 48, x + 38, y + 38, c, 60);
          }
        } else {
          p.text("SK8 ALL DAY", F_CHALK, 96, 260, 176, 0xf7d060, 500, 0, 0, 0, .05f);
          p.text("i <3 orchard st", F_CHALK, 50, 240, 84, 0x9ad8f0, 420, 0, 0, 0, -.04f);
          star(p, 0xf7a8c0, 470, 80, 40);
          p.ring(0xf4f0e0, 54, 60, 34, 7);
        }
      });
    struct Tag {
      const char *s;
      unsigned c, o;
      const char *f;
      float r;
    } tg[] = {{"KROM", 0x3ad0e8, 0x10103a, F_MARK, .08f},       {"ZEPH 1", 0xf23c78, 0x2a0a20, F_CHALK, -.05f}, {"SK8 NYC", 0xf7d02c, 0x1a1a1a, F_MARK, .03f},
              {"OLLIE", 0x7ee04a, 0x103010, F_FUTURA, -.06f},   {"DUSK", 0xb070ff, 0x180830, F_IMPACT, .1f},    {"TRE 02", 0xff7a2a, 0x2a1000, F_MARK, -.1f},
              {"no comply", 0xf0f0f0, 0x202020, F_BRUSH, .05f}, {"RAD!", 0xe23030, 0xffffff, F_FUTURA, .12f}};
    for (int i = 0; i < 8; i++)
      tTags[i] = A.add(480, 200, [&](Paint &p) {
        p.text(tg[i].s, tg[i].f, 150, 244, 94, 0x000000, 400, 0, 0x000000, 26, tg[i].r);
        p.text(tg[i].s, tg[i].f, 150, 240, 100, tg[i].c, 400, 0, tg[i].o, 20, tg[i].r);
        banded(p, tg[i].s, tg[i].f, 150, 240, 100, tg[i].c, hex(mix3(tg[i].c, 0xffffff, .55f)), 400, tg[i].r, 8);
      });
    paintWindows(A);
    tBoard = A.add(800, 210, [](Paint &p) {
      p.all(0xf5b81c);
      for (int i = 0; i < 16; i++) p.fill(i % 2 ? 0x111114 : 0xf5b81c, i * 50.f, 0, 50, 26);
      for (int i = 0; i < 16; i++) p.fill(i % 2 ? 0xf5b81c : 0x111114, i * 50.f, 184, 50, 26);
      p.text("NYC", F_IMPACT, 190, 400, 105, 0xd8301f, 420, 0, 0xfff4e0, 18);
      p.disc(0x111114, 110, 105, 50);
      p.disc(0xfff4e0, 110, 105, 34);
      p.disc(0x111114, 690, 105, 50);
      p.disc(0xfff4e0, 690, 105, 34);
    });
    const char *nn[] = {"THE DAILY BLOCK", "NIGHT OWL", "BOROUGH NEWS", "FREE WEEKLY"};
    unsigned nc[] = {0xb92020, 0x1f5fae, 0xd8a01c, 0x2c7a3c};
    for (int i = 0; i < 4; i++)
      tNews[i] = A.add(200, 200, [&](Paint &p) {
        p.all(nc[i]);
        p.text(nn[i], F_COND, 40, 100, 165, 0xffffff, 184);
        p.fill(0xe8e4d8, 20, 14, 160, 116);
        p.text(i == 3 ? "SKATE ISSUE" : i == 1 ? "RAT RACE" : "HEAT WAVE!", F_IMPACT, 44, 100, 100, 0x111111, 148);
        p.fill(0x6a6a66, 28, 24, 66, 52);
        for (int k = 0; k < 5; k++) p.fill(0x888880, 102, 26 + k * 10.f, 70, 4);
      });
    tMenu = A.add(200, 200, [](Paint &p) {
      p.all(0xffffff);
      p.text("HOT DOG  1.00", F_HELV, 26, 100, 165, 0x111111, 184);
      p.text("PRETZEL  1.00", F_HELV, 26, 100, 125, 0x111111, 184);
      p.text("KNISH  1.50", F_HELV, 26, 100, 85, 0x111111, 184);
      p.text("SODA  .75", F_HELV, 26, 100, 45, 0xc21d1d, 184);
    });
    tWork = A.add(200, 200, [](Paint &p) {
      p.poly(0x111111, {{100, 0}, {200, 100}, {100, 200}, {0, 100}});
      p.poly(0xf07818, {{100, 8}, {192, 100}, {100, 192}, {8, 100}});
      p.text("ROAD", F_COND, 42, 100, 128, 0x111111, 120);
      p.text("WORK", F_COND, 42, 100, 88, 0x111111, 130);
    });
    tShuttle = A.add(300, 200, [](Paint &p) {
      p.all(0xf6f3ea);
      p.fill(0x141414, 0, 150, 300, 50);
      p.text("SERVICE CHANGE", F_HELV, 30, 150, 175, 0xffffff, 270);
      p.text("NO TRAINS", F_COND, 58, 150, 112, 0xb3141b, 270);
      p.text("THIS WEEKEND. TAKE SHUTTLE", F_HELV, 20, 150, 66, 0x141414, 270);
      p.text("...OR JUST SKATE", F_MARK, 32, 150, 28, 0x1f5fae, 260);
    });
    tCD = A.add(300, 200, [](Paint &p) {
      p.all(0xf7e04a);
      p.text("CDs $5", F_MARK, 92, 150, 136, 0xd8301f, 270);
      p.text("3 FOR $12  * DVD $10", F_MARK, 36, 150, 50, 0x141414, 276);
    });
    tDJ = A.add(620, 200, [](Paint &p) {
      p.all(0x14141c);
      for (int i = 0; i < 31; i++) {
        float h = 14 + 120 * fabsf(sinf(i * .73f) * cosf(i * .31f));
        p.fill(i % 3 ? 0x7a50e0 : 0x40e0ff, i * 20.f + 3, 0, 14, h, .55f);
      }
      p.text("DJ KROM", F_FUTURA, 130, 310, 112, 0xffffff, 560, 0, 0xe5186f, 14);
      p.text("ALL VINYL  *  NO REQUESTS", F_COND, 30, 310, 26, 0xffe04a, 520);
    });
    tHydro = A.add(220, 200, [](Paint &p) {
      p.all(0xf4f0e2);
      p.text("FREE", F_IMPACT, 96, 110, 134, 0xd8301f, 200);
      p.text("works great!", F_MARK, 34, 110, 54, 0x141414, 200);
    });
    tVan = A.add(880, 190, [](Paint &p) {
      p.text("KIM'S SEAFOOD", F_COPPER, 98, 560, 122, 0xf4f0e0, 620);
      p.text("FRESH DAILY  *  WHOLESALE  *  555-0163", F_HELV, 30, 560, 44, 0xf4f0e0, 620);
      p.disc(0xf2a03c, 120, 100, 76, 44);
      p.poly(0xf2a03c, {{180, 100}, {236, 148}, {226, 100}, {236, 52}});
      p.disc(0x101820, 78, 112, 8);
      p.line(0x35567c, 104, 76, 104, 124, 5);
      for (int i = 0; i < 3; i++) p.line(0x35567c, 124 + i * 18.f, 84, 134 + i * 18.f, 116, 4);
    });
    tTruck = A.add(620, 190, [](Paint &p) {
      p.all(0xe6e3da);
      p.poly(0x1a7a3c, {{0, 0}, {620, 0}, {620, 60}, {0, 26}});
      p.poly(0xf2a01c, {{0, 26}, {620, 60}, {620, 76}, {0, 38}});
      p.text("DELUCA & SONS", F_ROCK, 82, 310, 138, 0xb3141b, 560);
      p.text("PRODUCE  *  BROOKLYN NY", F_COND, 34, 310, 82, 0x1a4a2c, 440);
    });
    tBanner = A.add(1240, 180, [](Paint &p) {
      p.all(0xf7f1de);
      p.fill(0xe5186f, 0, 0, 1240, 18);
      p.fill(0xe5186f, 0, 162, 1240, 18);
      p.text("BLOCK PARTY '02", F_FUTURA, 130, 620, 100, 0xe5186f, 900, 0, 0x2b1d4a, 10);
      p.text("DJs * SKATE JAM * FOOD * OCT 12 * WEST 47TH ST.", F_COND, 32, 620, 34, 0x2b1d4a, 900);
      for (float x : {100.f, 1140.f}) {
        star(p, 0xf7b32b, x, 92, 58);
        star(p, 0xe5186f, x, 92, 30);
      }
    });
    tBanner2 = A.add(1000, 180, [](Paint &p) {
      p.all(0x1f5fae);
      p.frame(0xffe04a, 8, 8);
      p.text("STREET CLOSED", F_IMPACT, 110, 500, 116, 0xffffff, 900);
      p.text("SAT 10AM - 10PM   *   SKATERS WELCOME, SLOW DOWN FOR GRANDMA", F_COND, 34, 500, 42, 0xffe04a, 920);
    });
    tMail = A.add(256, 160, [](Paint &p) {
      p.all(0x1e3f7d);
      p.text("U.S. MAIL", F_HELV, 44, 128, 100, 0xffffff, 230);
      p.fill(0xc23030, 0, 34, 256, 12);
      p.fill(0xffffff, 0, 48, 256, 6);
    });
    tMetro = A.add(640, 130, [](Paint &p) {
      p.all(0x141414);
      p.fill(0xffffff, 0, 112, 640, 5);
      p.text("47 Street", F_HELV, 58, 24, 62, 0xffffff, 410, -1);
      unsigned c[] = {0x1f5fae, 0x1f5fae, 0x3a8a3c};
      const char *l[] = {"2", "5", "9"};
      for (int i = 0; i < 3; i++) {
        p.disc(c[i], 474 + i * 62.f, 56, 27);
        p.text(l[i], F_HELV, 40, 474 + i * 62.f, 56, 0xffffff);
      }
    });
    tHot = A.add(420, 130, [](Paint &p) {
      p.all(0xf5c518);
      p.fill(0xc21d1d, 0, 0, 420, 24);
      p.fill(0xc21d1d, 0, 106, 420, 24);
      p.text("HOT DOGS  PRETZELS", F_COND, 58, 210, 66, 0xc21d1d, 396);
    });
    tCabDoor = A.add(420, 130, [](Paint &p) {
      p.text("NYC TAXI", F_HELV, 62, 24, 90, 0x111111, 300, -1);
      p.text("$2.00 Initial  30c per 1/5 mile", F_HELV, 22, 24, 34, 0x111111, 372, -1);
      p.disc(0x111111, 366, 90, 34);
      p.text("4G21", F_HELV, 26, 366, 90, 0xf0b010, 56);
    });
    tFresh = A.add(420, 130, [](Paint &p) {
      p.all(0xf4f0e2);
      p.frame(0x1a7a3c, 6, 6);
      p.text("FRESH  4 / $1.00", F_MARK, 64, 210, 66, 0xb3141b, 380);
    });
    tCrown = A.add(420, 130, [](Paint &p) {
      p.all(0x5a4a3a);
      p.fill(0x2c241c, 0, 0, 420, 8);
      p.fill(0x2c241c, 0, 122, 420, 8);
      p.text("SHIPPING & RECEIVING", F_COPPER, 60, 210, 66, 0xf0e6cc, 390);
    });
    tOneWay = A.add(360, 110, [](Paint &p) {
      p.all(0x101010);
      p.poly(0xffffff, {{12, 40}, {270, 40}, {270, 12}, {348, 55}, {270, 98}, {270, 70}, {12, 70}});
      p.text("ONE WAY", F_HELV, 26, 140, 55, 0x101010, 230);
    });
    tPoliceDoor = A.add(640, 100, [](Paint &p) {
      p.fill(0x1c4494, 0, 68, 640, 16);
      p.text("POLICE", F_HELV, 58, 210, 32, 0x1c4494, 330);
      p.text("DIAL 911", F_HELV, 26, 520, 32, 0x1c4494, 200);
    });
    tPay = A.add(256, 96, [](Paint &p) {
      p.all(0x1d3e8c);
      p.text("PHONE", F_HELV, 60, 128, 48, 0xffffff, 230);
    });
    tPolice = A.add(640, 80, [](Paint &p) {
      p.all(0x2456a8);
      p.text("POLICE LINE   DO NOT CROSS", F_HELV, 52, 320, 40, 0xffffff, 600);
    });
    tTaxi = A.add(256, 80, [](Paint &p) {
      p.all(0xf7e27a);
      p.text("4G21", F_HELV, 60, 128, 40, 0x111111, 150);
      p.text("OFF", F_HELV, 20, 34, 40, 0x6a5a20, 50);
      p.text("DUTY", F_HELV, 20, 222, 40, 0x6a5a20, 50);
    });
    tPlate = A.add(200, 100, [](Paint &p) {
      p.all(0xe9891c);
      p.text("BLK PRTY", F_HELV, 44, 100, 46, 0x1c2c5a, 180);
      p.text("NEW YORK", F_HELV, 18, 100, 84, 0x1c2c5a, 180);
    });
    tMeter = A.add(100, 100, [](Paint &p) {
      p.all(0xd8dcdc);
      p.fill(0xb3141b, 8, 60, 84, 32);
      p.text("EXPIRED", F_HELV, 18, 50, 76, 0xffffff, 78);
      p.text("25c 15MIN", F_HELV, 16, 50, 36, 0x111111, 84);
    });
  }

  void lamp(float x, float z, float yaw) {
    MB m = mb();
    m.X = mAt({x, CURB, z}, yaw);
    m.st = S(0x24302c, M_METAL, .5f, 0, .2f);
    m.cyl({0, 0, 0}, {0, .5f, 0}, .17f, .13f, 12);
    m.cyl({0, .5f, 0}, {0, 7.2f, 0}, .085f, .06f, 10);
    std::vector<vec3> a;
    for (int i = 0; i <= 8; i++) {
      float t = i / 8.f;
      a.push_back({t * 2.1f, 7.2f + sinf(t * PI * .5f) * .75f, 0});
    }
    m.tube(a, .04f, 8);
    m.box({2.3f, 7.9f, 0}, {.38f, .07f, .14f});
    m.st = S(0xffe2b0, M_GLOW, .5f, .55f);
    m.box({2.32f, 7.82f, 0}, {.28f, .02f, .1f});
    if (x != 0 || z != 0) emit.push_back({6, xform(m.X, {2.32f, 7.7f, 0})});
    solid(SOL_CYL, {x, 0, z}, {.12f, 0, .12f}, 0, 0, 7, 7, SF_METAL, true);
  }
  void hydrant(float x, float z, float yaw) {
    MB m = mb();
    m.X = mAt({x, CURB, z}, yaw);
    m.st = S(0xb8261c, M_METAL, .45f);
    m.cyl({0, 0, 0}, {0, .06f, 0}, .19f, .19f, 14);
    m.cyl({0, .06f, 0}, {0, .56f, 0}, .115f, .105f, 14);
    m.st = S(0xc9ccd0, M_METAL, .4f, 0, .8f);
    m.cyl({0, .56f, 0}, {0, .6f, 0}, .15f, .15f, 14);
    m.ball({0, .6f, 0}, {.125f, .12f, .125f}, 14, 8);
    m.cyl({0, .7f, 0}, {0, .78f, 0}, .035f, .03f, 6);
    m.st = S(0xb8261c, M_METAL, .45f);
    m.cyl({0, .42f, -.2f}, {0, .42f, .2f}, .055f, .055f, 10);
    m.cyl({0, .4f, 0}, {.2f, .4f, 0}, .08f, .08f, 12);
    solid(SOL_CYL, {x, 0, z}, {.17f, 0, .17f}, 0, 0, .86f, .86f, SF_METAL, true);
    if (yaw != 0) {
      emit.push_back({0, vec3{x, CURB + .4f, z} + yawDir(yaw) * .22f});
    }
  }
  void mailbox(float x, float z, float yaw) {
    MB m = mb();
    m.X = mAt({x, CURB, z}, yaw);
    m.st = S(0x1e3f7d, M_CARPAINT, .4f);
    m.roundBox({0, .68f, 0}, {.29f, .46f, .27f}, .03f);
    std::vector<Ring> r;
    for (int i = 0; i <= 1; i++) r.push_back({{i ? .29f : -.29f, 1.12f, 0}, {0, .24f, 0}, {0, 0, .27f}, rgb(0x1e3f7d), M_CARPAINT, .4f});
    m.loft(r.data(), 2, 20);
    for (float a : {-.22f, .22f})
      for (float b : {-.2f, .2f}) m.box({a, .11f, b}, {.03f, .11f, .03f});
    m.st = S(0x16305e, M_METAL, .5f);
    m.box({.3f, 1.16f, 0}, {.02f, .07f, .2f});
    sign(xform(m.X, {-.22f, .62f, .275f}), xdir(m.X, {.44f, 0, 0}), {0, .28f, 0}, tMail);
    sign(xform(m.X, {.22f, .62f, -.275f}), xdir(m.X, {-.44f, 0, 0}), {0, .28f, 0}, tMail);
    solid(SOL_BOX, {x, 0, z}, {.3f, 0, .28f}, yaw, 0, 1.4f, 1.4f, SF_METAL, true);
  }
  void newsbox(float x, float z, float yaw, int k) {
    MB m = mb();
    m.X = mAt({x, CURB, z}, yaw);
    unsigned c[] = {0xb92020, 0x1f5fae, 0xd8a01c, 0x2c7a3c};
    m.st = S(c[k & 3], M_CARPAINT, .4f);
    m.roundBox({0, .72f, 0}, {.22f, .36f, .22f}, .02f);
    m.box({0, .18f, 0}, {.05f, .18f, .05f});
    m.box({0, .02f, 0}, {.2f, .02f, .2f});
    sign(xform(m.X, {.225f, .42f, .19f}), xdir(m.X, {0, 0, -.38f}), {0, .6f, 0}, tNews[k & 3]);
    solid(SOL_BOX, {x, 0, z}, {.23f, 0, .23f}, yaw, 0, 1.22f, 1.22f, SF_METAL, true);
  }
  void trash(float x, float z) {
    MB m = mb();
    m.X = mAt({x, CURB, z});
    m.st = S(0x1f5a34, M_METAL, .5f);
    for (int i = 0; i < 20; i++) {
      float a = TAU * i / 20;
      m.cyl({cosf(a) * .24f, .04f, sinf(a) * .24f}, {cosf(a) * .32f, .86f, sinf(a) * .32f}, .012f, .012f, 4, false);
    }
    for (float h : {.06f, .45f, .86f}) {
      float r = lerp(.24f, .32f, h / .86f);
      std::vector<vec3> p;
      for (int i = 0; i <= 20; i++) {
        float a = TAU * i / 20;
        p.push_back({cosf(a) * r, h, sinf(a) * r});
      }
      for (int i = 0; i < 20; i++) m.cyl(p[i], p[i + 1], .017f, .017f, 5, false);
    }
    m.st = S(0x20201f, M_CLOTH, .5f);
    m.cyl({0, .05f, 0}, {0, .78f, 0}, .2f, .29f, 12);
    Rng r((int)(x * 7 + z));
    for (int i = 0; i < 7; i++) {
      m.st = S(i & 1 ? 0xe8e2d2 : 0x9c6b3c, M_PLAIN);
      m.X = mAt({x + r.r(-.15f, .15f), CURB + .82f + r.r(0, .06f), z + r.r(-.15f, .15f)}, r.r(0, 6)) * mQuat(qaxis(r.dir(), 1));
      m.box({0, 0, 0}, {.07f, .05f, .05f});
    }
    solid(SOL_CYL, {x, 0, z}, {.32f, 0, .32f}, 0, 0, 1.0f, 1.0f, SF_METAL, true);
  }
  void payphone(float x, float z, float yaw) {
    MB m = mb();
    m.X = mAt({x, CURB, z}, yaw);
    m.st = S(0xaab0b4, M_METAL, .35f, 0, .85f);
    m.cyl({0, 0, 0}, {0, 1.1f, 0}, .06f, .06f, 10);
    m.box({-.2f, 1.55f, 0}, {.03f, .5f, .36f});
    for (float s : {-.36f, .36f}) m.box({.02f, 1.55f, s}, {.24f, .5f, .02f});
    m.box({.02f, 2.06f, 0}, {.26f, .03f, .38f});
    m.st = S(0x202226, M_METAL, .4f, 0, .3f);
    m.roundBox({-.08f, 1.5f, 0}, {.1f, .3f, .16f}, .02f);
    m.st = S(0x111111, M_RUBBER, .5f);
    m.cyl({.04f, 1.36f, -.11f}, {.04f, 1.62f, -.11f}, .028f, .028f, 8);
    for (float s : {-.385f, .385f}) sign(xform(m.X, {s < 0 ? .24f : -.2f, 1.72f, s}), xdir(m.X, {s < 0 ? -.44f : .44f, 0, 0}), {0, .2f, 0}, tPay, .12f);
    sign(xform(m.X, {-.235f, 1.18f, -.33f}), xdir(m.X, {0, 0, .66f}), {0, .25f, 0}, tPay, .10f);
    sign(xform(m.X, {-.235f, 1.46f, -.22f}), xdir(m.X, {0, 0, .44f}), {0, .55f, 0}, tPosters[3]);
    decal(m, {.025f, 1.70f, .14f}, {0, 0, -.28f}, {0, .09f, 0}, tPay, .1f);
    m.st = S(0xc8ccd0, M_METAL, .3f, 0, .9f);
    for (int i = 0; i < 12; i++) m.box({.022f, 1.60f - (i / 3) * .055f, .09f - (i % 3) * .05f}, {.006f, .018f, .017f});
    m.box({.022f, 1.30f, .04f}, {.006f, .04f, .06f});
    std::vector<vec3> cd;
    for (int i = 0; i <= 6; i++) {
      float t = i / 6.f;
      cd.push_back({.05f + .05f * sinf(t * PI), 1.36f - .22f * sinf(t * PI * .9f), lerp(-.11f, .08f, t)});
    }
    m.st = S(0x8a8e92, M_METAL, .3f, 0, .9f);
    for (int i = 0; i < 6; i++) m.cyl(cd[i], cd[i + 1], .008f, .008f, 5, false);
    for (float q : {1.36f, 1.62f}) {
      m.st = S(0x111111, M_RUBBER, .5f);
      m.cyl({.03f, q, -.11f}, {.075f, q, -.11f}, .034f, .034f, 10);
    }
    solid(SOL_BOX, {x, 0, z}, {.26f, 0, .38f}, yaw, 0, 2.2f, 2.2f, SF_METAL, true);
  }
  void bench(float x, float z, float yaw, const char *name = "Park Bench") {
    float by = ground(x, z, 3).y;
    MB m = mb();
    m.X = mAt({x, by, z}, yaw);
    m.st = S(0x6b4a2a, M_WOOD, .7f);
    for (int i = 0; i < 4; i++) m.box({0, .45f, -.18f + i * .13f}, {.95f, .02f, .055f});
    for (int i = 0; i < 3; i++) m.box({0, .58f + i * .13f, .27f + i * .025f}, {.95f, .05f, .015f});
    m.st = S(0x23282a, M_METAL, .5f, 0, .3f);
    for (float s : {-.85f, 0.f, .85f}) {
      m.box({s, .22f, -.12f}, {.025f, .22f, .025f});
      m.box({s, .42f, .26f}, {.025f, .42f, .025f});
      m.box({s, .425f, .05f}, {.025f, .015f, .24f});
      if (s != 0) {
        m.box({s * 1.06f, .66f, .03f}, {.025f, .015f, .25f});
        m.box({s * 1.06f, .54f, -.19f}, {.02f, .12f, .02f});
      }
    }
    solid(SOL_BOX, {x, 0, z}, {.95f, 0, .25f}, yaw, 0, by + .47f, by + .47f, SF_WOOD, true);
    vec3 f = yawDir(yaw), r{-f.z, 0, f.x};
    vec3 c = vec3{x, by + .47f, z} - r * .24f;
    rail({c - f * .95f, c + f * .95f}, SF_WOOD, name);
  }
  void picnic(float x, float z, float yaw) {
    float by = ground(x, z, 3).y;
    MB m = mb();
    m.X = mAt({x, by, z}, yaw);
    m.st = S(0x8a5c34, M_WOOD, .7f);
    for (int i = 0; i < 5; i++) m.box({0, .74f, -.3f + i * .15f}, {1.0f, .022f, .068f});
    for (float s : {-.72f, .72f})
      for (int i = 0; i < 2; i++) m.box({0, .44f, s + (i - .5f) * .15f}, {1.0f, .022f, .068f});
    m.st = S(0x5a3c22, M_WOOD, .8f);
    for (float s : {-.75f, .75f}) {
      m.box({s, .38f, 0}, {.03f, .05f, .78f});
      m.box({s, .68f, 0}, {.03f, .04f, .36f});
      for (float q : {-1.f, 1.f}) {
        mat4 X = m.X;
        m.X = m.X * mTrans({s, .36f, q * .36f}) * mQuat(qaxis({1, 0, 0}, -q * .42f));
        m.box({0, 0, 0}, {.035f, .39f, .05f});
        m.X = X;
      }
    }
    solid(SOL_BOX, {x, 0, z}, {1.0f, 0, .37f}, yaw, 0, by + .76f, by + .76f, SF_WOOD, true);
    for (float s : {-.72f, .72f})
      solid(SOL_BOX, vec3{x, 0, z} + vec3{-sinf(yaw) * s, 0, cosf(yaw) * s}, {1.0f, 0, .14f}, yaw, 0, by + .46f, by + .46f, SF_WOOD, true);
    vec3 f = yawDir(yaw), r{-f.z, 0, f.x}, c{x, by + .765f, z};
    rail({c - r * .36f - f, c - r * .36f + f}, SF_WOOD, "Picnic Table");
    rail({c + r * .36f - f, c + r * .36f + f}, SF_WOOD, "Picnic Table");
  }
  void tree(float x, float z, float h, unsigned leaf, int seed, bool pit = true, int leaves = 620, float spread = 1.f) {
    Rng r(seed);
    float by = ground(x, z, 3).y;
    MB m = mb();
    m.X = mAt({x, by, z}, r.r(0, 6));
    if (pit) {
      m.st = S(0x3b2c20, M_ROOF);
      m.box({0, .01f, 0}, {.6f, .012f, .6f});
      m.st = S(0x2a2e2c, M_METAL, .6f);
      for (int s = 0; s < 4; s++) {
        float a = s * PI / 2;
        m.cyl({cosf(a) * .6f - sinf(a) * .6f, .02f, sinf(a) * .6f + cosf(a) * .6f}, {cosf(a) * .6f + sinf(a) * .6f, .02f, sinf(a) * .6f - cosf(a) * .6f}, .02f,
              .02f, 5);
      }
    }
    m.st = S(0x4a3a2c, M_WOOD, .9f, 0, 1);
    vec3 p{0, 0, 0};
    float rad = .13f;
    std::vector<vec3> tips;
    vec3 d{0, 1, 0};
    for (int i = 0; i < 5; i++) {
      vec3 q = p + d * (h * .11f);
      m.cyl(p, q, rad, rad * .88f, 9, false);
      rad *= .88f;
      p = q;
      d = norm(d + vec3{r.r(-.12f, .12f), .3f, r.r(-.12f, .12f)});
    }
    for (int b = 0; b < 9; b++) {
      float a = TAU * b / 9 + r.r(-.3f, .3f);
      vec3 q = p - vec3{0, r.r(0, h * .12f), 0}, e = norm(vec3{cosf(a), r.r(.5f, 1.4f), sinf(a)});
      float R0 = rad * .55f;
      for (int i = 0; i < 3; i++) {
        vec3 n = q + vec3{e.x * spread, e.y, e.z * spread} * (h * r.r(.08f, .12f));
        m.cyl(q, n, R0, R0 * .65f, 6, false);
        R0 *= .65f;
        q = n;
        e = norm(e + r.dir() * .45f + vec3{0, .15f, 0});
        tips.push_back(q);
      }
    }
    vec3 lc = rgb(leaf);
    vec3 ctr = p + vec3{0, h * .16f, 0};
    for (int i = 0; i < leaves; i++) {
      vec3 t = tips[r.i((int)tips.size())] + r.dir() * r.r(.05f, h * .13f);
      vec3 n = norm(norm(t - ctr) + r.dir() * .7f), u = norm(cross(n, r.dir())), w = cross(n, u);
      float s = r.r(.16f, .30f) * (leaves < 500 ? 1.2f : 1);
      float k = r.r(.7f, 1.15f);
      m.st = S(vec3{lc.x * k, lc.y * k * r.r(.9f, 1.1f), lc.z * k}, M_LEAF, .8f);
      vec2 o{(float)r.i(9), (float)r.i(9)};
      vec3 nn = norm(norm(t - ctr) * 1.3f + n * .4f);
      uint32_t a = m.vert(t - u * s - w * s, nn, {o.x, o.y});
      m.vert(t + u * s - w * s, nn, {o.x + 1, o.y});
      m.vert(t + u * s + w * s, nn, {o.x + 1, o.y + 1});
      m.vert(t - u * s + w * s, nn, {o.x, o.y + 1});
      m.tri(a, a + 1, a + 2);
      m.tri(a, a + 2, a + 3);
    }
    solid(SOL_CYL, {x, 0, z}, {.16f, 0, .16f}, 0, 0, by + 3, by + 3, SF_WOOD, true);
  }
  void planter(vec3 lo, vec3 hi, const char *name, int seed) {
    ledge(lo, hi, S(0x9a938a, M_STONE, .8f, 0, .1f), SF_CONCRETE, name, S(0xb5afa4, M_STONE, .6f, 0, .4f), false);
    MB m = mb();
    m.st = S(0x3b2c20, M_ROOF);
    m.bbox({lo.x + .22f, hi.y - .02f, lo.z + .22f}, {hi.x - .22f, hi.y + .012f, hi.z - .22f});
    Rng r(seed);
    for (int i = 0; i < 460; i++) {
      vec3 p{r.r(lo.x + .3f, hi.x - .3f), hi.y + r.r(.03f, .30f), r.r(lo.z + .3f, hi.z - .3f)};
      vec3 n = norm(r.dir() + vec3{0, .8f, 0}), u = norm(cross(n, r.dir())), w = cross(n, u);
      float s = r.r(.055f, .11f);
      m.st = S(r.chance(.12f) ? rgb(0xd8566a) : rgb(0x4c6e2c) * r.r(.7f, 1.3f), M_LEAF);
      m.quadUV(p - u * s - w * s, p + u * s - w * s, p + u * s + w * s, p - u * s + w * s, {0, 0, 1, 1});
    }
  }
  void cone(float x, float z) {
    float y = ground(x, z, 2).y;
    MB m = mb();
    m.X = mAt({x, y, z});
    m.st = S(0xf06a14, M_PLAIN, .5f);
    m.box({0, .015f, 0}, {.17f, .015f, .17f});
    m.cyl({0, .03f, 0}, {0, .3f, 0}, .12f, .068f, 14, false);
    m.cyl({0, .44f, 0}, {0, .66f, 0}, .042f, .02f, 14);
    m.st = S(0xf2f0ea, M_PLAIN, .4f);
    m.cyl({0, .3f, 0}, {0, .44f, 0}, .068f, .042f, 14, false);
  }
  void sawhorse(float x, float z, float yaw) {
    MB m = mb();
    m.X = mAt({x, 0, z}, yaw);
    m.st = S(0x2456a8, M_WOOD, .7f);
    m.box({0, .83f, 0}, {1.3f, .1f, .03f});
    for (float s : {-1.f, 1.f})
      for (float q : {-1.f, 1.f}) {
        mat4 X = m.X;
        m.X = X * mTrans({s, .42f, q * .16f}) * mQuat(qaxis({1, 0, 0}, -q * .36f));
        m.box({0, 0, 0}, {.045f, .44f, .025f});
        m.X = X;
      }
    for (float s : {-1.f, 1.f}) sign(xform(m.X, {-1.25f * s, .74f, .034f * s}), xdir(m.X, {2.5f * s, 0, 0}), {0, .18f, 0}, tPolice);
    solid(SOL_BOX, {x, 0, z}, {1.3f, 0, .12f}, yaw, 0, .93f, .93f, SF_WOOD, true);
    vec3 f = yawDir(yaw), c{x, .93f, z};
    rail({c - f * 1.3f, c + f * 1.3f}, SF_WOOD, "Police Barricade");
  }
  void jersey(float x, float z, float yaw, float L, unsigned col, int tag) {
    MB m = mb();
    m.X = mAt({x, 0, z}, yaw);
    m.st = S(col, M_STONE, .85f, 0, 1);
    float h = L * .5f;
    vec2 pr[] = {{.3f, 0}, {.3f, .08f}, {.12f, .33f}, {.08f, .8f}};
    for (int s = -1; s <= 1; s += 2)
      for (int i = 0; i < 3; i++) {
        vec3 a{-h * s, pr[i].y, pr[i].x * s}, b{h * s, pr[i].y, pr[i].x * s}, c{h * s, pr[i + 1].y, pr[i + 1].x * s}, d{-h * s, pr[i + 1].y, pr[i + 1].x * s};
        m.quad(a, b, c, d);
      }
    m.quad({-h, .8f, .08f}, {h, .8f, .08f}, {h, .8f, -.08f}, {-h, .8f, -.08f});
    for (int s = -1; s <= 1; s += 2)
      for (int i = 0; i < 3; i++)
        m.quad({h * s, pr[i].y, pr[i].x * s}, {h * s, pr[i].y, -pr[i].x * s}, {h * s, pr[i + 1].y, -pr[i + 1].x * s}, {h * s, pr[i + 1].y, pr[i + 1].x * s});
    if (tag >= 0)
      for (float s : {-1.f, 1.f})
        sign(xform(m.X, {-.8f * s, .34f, .123f * s}), xdir(m.X, {1.6f * s, 0, 0}), xdir(m.X, {0, .44f, -.037f * s}), tTags[(tag + (s > 0)) & 7]);
    solid(SOL_BOX, {x, 0, z}, {h, 0, .14f}, yaw, 0, .8f, .8f, SF_CONCRETE, true);
    vec3 f = yawDir(yaw), c{x, .8f, z};
    rail({c - f * h, c + f * h}, SF_CONCRETE, "Jersey Barrier");
  }
  void kicker(float x, float z, float yaw, float L, float w, float h, float by = 0) {  // plywood launch ramp on cinder blocks, rises along +x
    MB m = mb();
    m.X = mAt({x, by, z}, yaw);
    m.st = S(0xc49a62, M_PLY, .55f);
    m.quad({-L, .005f, w}, {L, h, w}, {L, h, -w}, {-L, .005f, -w});
    m.st = S(0x8d6a40, M_WOOD, .8f);
    for (float s : {-1.f, 1.f}) {
      vec3 a{-L, 0, w * s}, b{L, 0, w * s}, c{L, h, w * s};
      uint32_t i = m.vert(a, {0, 0, s}, {0, 0});
      m.vert(b, {0, 0, s}, {2 * L, 0});
      m.vert(c, {0, 0, s}, {2 * L, h});
      m.tri(i, i + 1, i + 2);
    }
    m.quad({L, 0, w}, {L, 0, -w}, {L, h, -w}, {L, h, w});
    m.st = S(0xb8bcc0, M_METAL, .35f, 0, .9f);
    m.quad({-L - .12f, .003f, w}, {-L + .25f, .012f + h * .25f / (2 * L), w}, {-L + .25f, .012f + h * .25f / (2 * L), -w}, {-L - .12f, .003f, -w});
    solid(SOL_WEDGE, {x, 0, z}, {L, 0, w}, yaw, by, by, by + h, SF_WOOD, true);
  }
  void quarter(float x, float z, float yaw, float L, float w, float h, float deck, const char *name,
               float by = CURB) {  // x,z = centre of the transition; rises along +x
    int si = solid(SOL_QUARTER, {x, 0, z}, {L, 0, w}, yaw, by, by, by + h, SF_WOOD);
    const Solid s = sol[si];
    MB m = mb();
    m.X = mAt({x, 0, z}, yaw);
    const int N = 18;
    std::vector<vec2> pr;
    float amax = asinf(2 * L / s.R);
    for (int i = 0; i <= N; i++) {
      float a = amax * i / N;
      pr.push_back({-L + s.R * sinf(a), by + s.R - s.R * cosf(a)});
    }
    m.st = S(0xb08a5a, M_PLY, .5f);
    float run = 0;
    for (int i = 0; i < N; i++) {
      float a0 = amax * i / N, a1 = amax * (i + 1) / N, r2 = run + len(pr[i + 1] - pr[i]);
      vec3 n0{-sinf(a0), cosf(a0), 0}, n1{-sinf(a1), cosf(a1), 0};
      uint32_t k = m.vert({pr[i].x, pr[i].y + .004f, w}, n0, {run, w});
      m.vert({pr[i + 1].x, pr[i + 1].y + .004f, w}, n1, {r2, w});
      m.vert({pr[i + 1].x, pr[i + 1].y + .004f, -w}, n1, {r2, -w});
      m.vert({pr[i].x, pr[i].y + .004f, -w}, n0, {run, -w});
      m.tri(k, k + 1, k + 2);
      m.tri(k, k + 2, k + 3);
      run = r2;
    }
    m.st = S(0x7c5c38, M_WOOD, .8f);
    for (float q : {-1.f, 1.f})
      for (int i = 0; i < N; i++) m.quad({pr[i].x, by, w * q}, {pr[i + 1].x, by, w * q}, {pr[i + 1].x, pr[i + 1].y, w * q}, {pr[i].x, pr[i].y, w * q});
    float x0 = L, x1 = L + 2 * deck;
    m.st = S(0xa27e50, M_WOOD, .7f);
    m.quad({x0, by + h, w}, {x1, by + h, w}, {x1, by + h, -w}, {x0, by + h, -w});
    m.st = S(0x6a4c2e, M_WOOD, .8f);
    m.quad({x1, by, w}, {x1, by, -w}, {x1, by + h, -w}, {x1, by + h, w});
    for (float q : {-1.f, 1.f}) m.quad({x0, by, w * q}, {x1, by, w * q}, {x1, by + h, w * q}, {x0, by + h, w * q});
    solid(SOL_BOX, vec3{x, 0, z} + yawDir(yaw) * (L + deck), {deck, 0, w}, yaw, by, by + h, by + h, SF_WOOD);
    m.st = S(0xc8ccd0, M_METAL, .28f, 0, .95f);
    m.cyl({L, by + h - .01f, -w}, {L, by + h - .01f, w}, .032f, .032f, 10);
    vec3 f = yawDir(yaw), r{-f.z, 0, f.x}, c = vec3{x, by + h + .02f, z} + f * L;
    rail({c - r * w, c + r * w}, SF_METAL, name);
  }
  void fenceBay(float L, float h, bool withRail) {
    MB m = mb();
    float hl = L * .5f;
    m.st = S(0x9aa0a2, M_METAL, .4f, 0, .8f);
    for (float x : {-hl, hl}) m.cyl({x, 0, 0}, {x, h, 0}, .035f, .035f, 8);
    m.cyl({-hl, h, 0}, {hl, h, 0}, .025f, .025f, 6, false);
    m.cyl({-hl, .05f, 0}, {hl, .05f, 0}, .015f, .015f, 5, false);
    m.st = S(0xa8aeb0, M_FENCE);
    m.quadUV({-hl, 0, 0}, {hl, 0, 0}, {hl, h, 0}, {-hl, h, 0}, {0, 0, L, h});
    solid(SOL_BOX, {0, 0, 0}, {hl, 0, .05f}, 0, 0, h, h, SF_METAL, true);
    if (withRail) rail({{-hl, h + .03f, 0}, {hl, h + .03f, 0}}, SF_METAL, "Chain-link Fence");
  }
  void fence(vec3 a, vec3 b, float h) {
    int k = h <= 1.5f ? PR_FENCE_LO : h <= 2.7f ? PR_FENCE_MD : h <= 3.8f ? PR_FENCE_HI : PR_BACKSTOP;
    tileRun(k, a, b, 3.0f);
  }
  void picketBay() {
    MB m = mb();
    m.st = S(0xf0ece2, M_PLAIN, .7f);
    m.bbox({-1.0f, .25f, -.04f}, {1.0f, .33f, 0});
    m.bbox({-1.0f, .68f, -.04f}, {1.0f, .76f, 0});
    for (float x = -.96f; x < .96f; x += .19f) m.bbox({x, .05f, 0}, {x + .11f, .95f, .03f}, 4);
    solid(SOL_BOX, {0, 0, 0}, {1.0f, 0, .05f}, 0, 0, .95f, .95f, SF_WOOD, true);
    rail({{-1.0f, .96f, 0}, {1.0f, .96f, 0}}, SF_WOOD, "Picket Fence");
  }
  void woodFenceBay() {
    MB m = mb();
    m.st = S(0x6a5a46, M_WOOD, .9f);
    m.bbox({-1.5f, 0, -.03f}, {1.5f, 1.9f, .03f}, 4);
    m.st = S(0x524436, M_WOOD, .9f);
    for (float x : {-1.46f, 0.f, 1.46f}) m.bbox({x - .04f, 0, -.05f}, {x + .04f, 1.92f, .05f}, 4);
    solid(SOL_BOX, {0, 0, 0}, {1.5f, 0, .05f}, 0, 0, 1.9f, 1.9f, SF_WOOD, true);
  }
  void hoardingBay() {
    MB m = mb();
    m.st = S(0x2f5a8a, M_PLY, .85f);
    m.bbox({-1.5f, 0, -.04f}, {1.5f, 2.5f, .02f}, 4);
    m.st = S(0x234266, M_WOOD, .9f);
    for (float x : {-1.46f, 1.46f}) m.bbox({x - .04f, 0, -.06f}, {x + .04f, 2.52f, .04f}, 4);
    decal(m, {-1.3f, .8f, .025f}, {2.6f, 0, 0}, {0, .62f, 0}, tShed);
    solid(SOL_BOX, {0, 0, 0}, {1.5f, 0, .06f}, 0, 0, 2.5f, 2.5f, SF_WOOD, true);
  }
  void ironFenceBay(float h) {
    MB m = mb();
    m.st = S(0x1f2424, M_METAL, .45f, 0, .35f);
    for (float y : {.12f, h - .18f}) m.bbox({-1.5f, y - .025f, -.025f}, {1.5f, y + .025f, .025f});
    for (float x = -1.42f; x <= 1.43f; x += .17f) m.bbox({x - .014f, .05f, -.014f}, {x + .014f, h, .014f}, 4);
    for (float x : {-1.5f, 1.5f}) {
      m.bbox({x - .038f, 0, -.038f}, {x + .038f, h + .08f, .038f}, 4);
      m.ball({x, h + .12f, 0}, {.05f, .05f, .05f}, 6, 4);
    }
    solid(SOL_BOX, {0, 0, 0}, {1.5f, 0, .06f}, 0, 0, h, h, SF_METAL, true);
  }
  void stoopRailProp() {
    MB m = mb();
    m.st = S(0x1d2322, M_METAL, .6f);
    for (int i = 0; i < 12; i++) m.cyl({-1.225f + i * .22f, 0, .45f}, {-1.225f + i * .22f, .95f, .45f}, .012f, .012f, 5, false);
    for (float y : {.12f, .9f}) m.bbox({-1.275f, y, .435f}, {1.275f, y + .03f, .465f});
    for (float q : {-1.275f, 1.275f}) {
      m.bbox({q - .02f, 0, .43f}, {q + .02f, 1.0f, .47f});
      for (float y : {.12f, .9f}) m.bbox({q - .015f, y, -.45f}, {q + .015f, y + .03f, .45f});
      for (int i = 1; i < 5; i++) m.cyl({q, 0, -.45f + i * .18f}, {q, .95f, -.45f + i * .18f}, .012f, .012f, 5, false);
    }
    m.st = S(0x6a6a62, M_PLAIN, .8f);
    for (int i = 0; i < 3; i++) {
      m.cyl({-.875f + i * .62f, 0, 0}, {-.875f + i * .62f, .66f, 0}, .21f, .24f, 14);
      m.cyl({-.875f + i * .62f, .66f, 0}, {-.875f + i * .62f, .72f, 0}, .26f, .20f, 14);
    }
    solid(SOL_BOX, {0, 0, 0}, {1.29f, 0, .46f}, 0, 0, .95f, .95f, SF_METAL, true);
  }
  void riverRailBay() {
    MB m = mb();
    m.st = S(0x3c4a4a, M_METAL, .5f, 0, .4f);
    for (float y : {.40f, .72f}) m.bbox({-1.25f, y - .022f, -.022f}, {1.25f, y + .022f, .022f});
    for (float x : {-1.25f, 1.25f}) m.bbox({x - .04f, 0, -.04f}, {x + .04f, 1.0f, .04f}, 4);
    m.st = S(0xb8bcc0, M_METAL, .3f, 0, .8f);
    m.bbox({-1.25f, .99f, -.045f}, {1.25f, 1.06f, .045f});
    solid(SOL_BOX, {0, 0, 0}, {1.25f, 0, .05f}, 0, 0, 1.06f, 1.06f, SF_METAL, true);
    rail({{-1.25f, 1.07f, 0}, {1.25f, 1.07f, 0}}, SF_METAL, "River Railing");
  }
  void cliffRailBay() {
    MB m = mb();
    m.st = S(0x2c3a34, M_METAL, .5f, 0, .3f);
    m.bbox({-1.25f, 1.02f, -.04f}, {1.25f, 1.08f, .04f});
    m.bbox({-1.25f, .225f, -.025f}, {1.25f, .275f, .025f});
    for (int k = 0; k <= 6; k++) m.box({lerp(-1.25f, 1.25f, k / 6.f), .54f, 0}, {.018f, .52f, .018f}, 12);
    solid(SOL_BOX, {0, 0, 0}, {1.25f, 0, .06f}, 0, 0, 1.06f, 1.06f, SF_METAL, true);
    rail({{-1.25f, 1.09f, 0}, {1.25f, 1.09f, 0}}, SF_METAL, "Palisade Railing");
  }
  void timberRailBay() {
    MB m = mb();
    m.st = S(0x6a5238, M_WOOD, .85f);
    m.bbox({-1.3f, 0, -.1f}, {1.3f, .36f, .1f}, 4);
    m.st = S(0x7a6248, M_WOOD, .8f);
    m.bbox({-1.3f, .36f, -.11f}, {1.3f, .42f, .11f});
    solid(SOL_BOX, {0, 0, 0}, {1.3f, 0, .11f}, 0, 0, .42f, .42f, SF_WOOD, true);
    rail({{-1.3f, .43f, 0}, {1.3f, .43f, 0}}, SF_WOOD, "Dead End Timber");
  }
  void bollardProp(float r, float h, unsigned col) {
    MB m = mb();
    m.st = S(col, M_PLAIN, .4f);
    m.cyl({0, 0, 0}, {0, h, 0}, r, r, 10);
    m.ball({0, h, 0}, {r, r * .6f, r}, 10, 5);
    solid(SOL_CYL, {0, 0, 0}, {r + .01f, 0, r + .01f}, 0, 0, h, h, SF_METAL, true);
  }
  void lanternProp() {
    MB m = mb();
    m.st = S(0x1f2a26, M_METAL, .45f, 0, .35f);
    m.cyl({0, 0, 0}, {0, .55f, 0}, .19f, .12f, 8);
    m.cyl({0, .55f, 0}, {0, 3.05f, 0}, .065f, .05f, 8);
    m.cyl({0, 3.05f, 0}, {0, 3.22f, 0}, .06f, .15f, 8);
    m.st = S(0xffe6b8, M_GLOW, .2f, .35f);
    m.cyl({0, 3.22f, 0}, {0, 3.60f, 0}, .13f, .19f, 8);
    m.st = S(0x1f2a26, M_METAL, .45f, 0, .35f);
    m.cyl({0, 3.60f, 0}, {0, 3.82f, 0}, .22f, .06f, 8);
    solid(SOL_CYL, {0, 0, 0}, {.1f, 0, .1f}, 0, 0, 3.7f, 3.7f, SF_METAL, true);
  }
  void roofPoleProp() {
    MB m = mb();
    m.st = S(0x5a5e60, M_METAL, .45f, 0, .5f);
    m.cyl({0, 0, 0}, {0, 6, 0}, .09f, .06f, 8, false);
    m.box({0, 6.02f, 0}, {.7f, .05f, .16f});
    m.st = S(0xfff0cc, M_GLOW, .2f, .9f);
    m.box({0, 5.95f, 0}, {.6f, .02f, .12f});
    solid(SOL_CYL, {0, 0, 0}, {.12f, 0, .12f}, 0, 0, 6, 6, SF_METAL, true);
  }
  void floodPoleProp() {
    MB m = mb();
    m.st = S(0xf2c21a, M_METAL, .45f, 0, .3f);
    m.cyl({0, 0, 0}, {0, 8, 0}, .09f, .07f, 8, false);
    m.box({0, 8.1f, 0}, {.92f, .34f, .12f});
    m.st = S(0xfff6dc, M_GLOW, .15f, 1.0f);
    m.box({0, 8.1f, .11f}, {.82f, .26f, .02f});
    solid(SOL_CYL, {0, 0, 0}, {.15f, 0, .15f}, 0, 0, 8, 8, SF_METAL, true);
  }
  void precinctLampProp() {
    MB m = mb();
    m.st = S(0x283230, M_METAL, .45f, 0, .4f);
    m.cyl({0, 0, 0}, {0, .4f, 0}, .16f, .12f, 8);
    m.cyl({0, .4f, 0}, {0, 2.65f, 0}, .10f, .07f, 8);
    m.st = S(0x52e0b8, M_GLOW, .2f, .85f);
    m.ball({0, 2.86f, 0}, {.24f, .24f, .24f}, 10, 7);
    solid(SOL_CYL, {0, 0, 0}, {.16f, 0, .16f}, 0, 0, 3.0f, 3.0f, SF_METAL, true);
  }
  void boxPlanterProp() {
    MB m = mb();
    m.st = S(0x8a7a68, M_STONE, .85f);
    m.bbox({-.3f, 0, -.3f}, {.3f, .6f, .3f}, 4);
    m.st = S(0x3a2e22, M_STONE, .95f);
    m.bbox({-.26f, .55f, -.26f}, {.26f, .61f, .26f});
    Rng r(41);
    m.st = S(0x3b6a38, M_LEAF, .8f);
    for (int i = 0; i < 24; i++) {
      float a = r.r(0, TAU), rr = r.r(.05f, .28f), y = r.r(.62f, 1.22f);
      m.ball({cosf(a) * rr, y, sinf(a) * rr}, {.14f, .12f, .14f}, 5, 4);
    }
    solidBox({-.3f, 0, -.3f}, {.3f, .6f, .3f}, SF_CONCRETE, true);
  }
  void parkSignProp() {
    MB m = mb();
    m.st = S(0x4a5250, M_METAL, .5f, 0, .5f);
    m.cyl({0, 0, 0}, {0, 7.2f, 0}, .09f, .08f, 8);
    m.st = S(0x24282a, M_METAL, .45f);
    m.bbox({-.09f, 2.8f, -.55f}, {.09f, 6.8f, .55f});
    decal(m, {.095f, 2.85f, .52f}, {0, 0, -1.04f}, {0, 3.9f, 0}, tPark, .45f);
    decal(m, {-.095f, 2.85f, -.52f}, {0, 0, 1.04f}, {0, 3.9f, 0}, tPark, .45f);
    solid(SOL_CYL, {0, 0, 0}, {.12f, 0, .12f}, 0, 0, 7.0f, 7.0f, SF_METAL, true);
  }
  void parkBoothProp() {
    MB m = mb();
    m.st = S(0xe0c020, M_PLAIN, .5f);
    m.bbox({-.8f, 0, -.8f}, {.8f, 2.5f, .8f}, 4);
    m.st = S(0x20262c, M_PLAIN, .15f);
    m.bbox({-.82f, 1.0f, -.6f}, {.82f, 2.15f, .6f});
    m.bbox({-.6f, 1.0f, -.82f}, {.6f, 2.15f, .82f});
    m.st = S(0x2a2e30, M_METAL, .4f);
    m.bbox({-1.0f, 2.5f, -1.0f}, {1.0f, 2.62f, 1.0f});
    decal(m, {-.95f, 2.65f, .92f}, {1.9f, 0, 0}, {0, .97f, 0}, tRates);
    solidBox({-.8f, 0, -.8f}, {.8f, 2.5f, .8f}, SF_METAL, true);
  }
  void chairProp() {
    MB m = mb();
    m.st = S(0x1f4a34, M_METAL, .45f, 0, .35f);
    for (int i = 0; i < 4; i++) m.box({0, .44f, -.14f + i * .095f}, {.21f, .012f, .032f});
    for (int i = 0; i < 2; i++) m.box({0, .68f + i * .13f, -.18f}, {.21f, .04f, .012f});
    for (float s : {-.19f, .19f}) {
      m.cyl({s, 0, .16f}, {s, .44f, -.16f}, .012f, .012f, 5, false);
      m.cyl({s, 0, -.16f}, {s, .88f, -.18f}, .012f, .012f, 5, false);
    }
    solid(SOL_BOX, {0, 0, 0}, {.24f, 0, .22f}, 0, 0, .88f, .88f, SF_METAL, true);
  }
  void cafeTableProp(bool umb) {
    MB m = mb();
    m.st = S(0x1f4a34, M_METAL, .45f, 0, .35f);
    m.cyl({0, 0, 0}, {0, .025f, 0}, .24f, .24f, 10);
    m.cyl({0, .025f, 0}, {0, .71f, 0}, .03f, .03f, 8, false);
    m.cyl({0, .71f, 0}, {0, .74f, 0}, .44f, .44f, 14);
    if (umb) {
      m.st = S(0x6e5032, M_WOOD, .8f);
      m.cyl({0, .74f, 0}, {0, 2.58f, 0}, .025f, .025f, 6, false);
      m.st = S(0x286246, M_CLOTH, .85f);
      m.cyl({0, 2.12f, 0}, {0, 2.58f, 0}, 1.32f, .05f, 8);
    }
    solid(SOL_CYL, {0, 0, 0}, {.44f, 0, .44f}, 0, 0, .74f, .74f, SF_METAL, true);
  }
  void cratesProp() {
    MB m = mb();
    crate(m, {-.2f, 0, -.05f}, .1f, 0x1f5fae, 2);
    crate(m, {-.18f, .285f, -.03f}, -.15f, 0xd8301f);
    crate(m, {.22f, 0, 0}, .4f, 0xf2c21a);
    solidBox({-.42f, 0, -.25f}, {.44f, .60f, .22f}, SF_WOOD, true);
  }
  void hoopProp() {
    MB m = mb();
    Finish steel = S(0x3a4246, M_METAL, .48f, 0, .4f);
    Finish orange = S(0xd8481f, M_METAL, .42f);
    // Anchored base collar + heavy galvanized gooseneck pole
    m.st = steel;
    m.cyl({0, 0, 0}, {0, .09f, 0}, .14f, .12f, 10);
    m.cyl({0, .09f, 0}, {0, 3.15f, 0}, .085f, .075f, 10);
    m.cyl({0, 3.15f, 0}, {.16f, 3.48f, 0}, .074f, .066f, 8);
    m.cyl({.16f, 3.48f, 0}, {.52f, 3.60f, 0}, .066f, .058f, 8);
    m.cyl({.52f, 3.60f, 0}, {.89f, 3.44f, 0}, .058f, .052f, 8);
    // Rear steel H-frame and diagonal backboard braces
    m.box({.905f, 3.44f, 0}, {.022f, .34f, .04f});
    m.box({.905f, 3.44f, 0}, {.022f, .04f, .50f});
    for (float s : {-1.f, 1.f}) m.cyl({.52f, 3.60f, 0}, {.91f, 3.74f, s * .42f}, .018f, .016f, 6);
    // Regulation backboard (1.80m x 1.08m, bottom at 2.90m, rim at 3.05m) with steel edge frame
    m.box({.95f, 3.97f, 0}, {.034f, .022f, .90f});
    m.box({.95f, 2.91f, 0}, {.034f, .022f, .90f});
    for (float s : {-1.f, 1.f}) m.box({.95f, 3.44f, s * .88f}, {.034f, .52f, .022f});
    m.st = S(0xeceae2, M_PLAIN, .55f);
    m.box({.95f, 3.44f, 0}, {.028f, .51f, .86f});
    // Outer orange target border + hollow shooter's square outline (not a solid block)
    m.st = orange;
    m.box({.981f, 3.925f, 0}, {.004f, .020f, .84f});
    m.box({.981f, 2.955f, 0}, {.004f, .020f, .84f});
    for (float s : {-1.f, 1.f}) m.box({.981f, 3.44f, s * .82f}, {.004f, .465f, .020f});
    m.box({.982f, 3.072f, 0}, {.005f, .022f, .30f});
    m.box({.982f, 3.478f, 0}, {.005f, .022f, .30f});
    for (float s : {-1.f, 1.f}) m.box({.982f, 3.275f, s * .278f}, {.005f, .185f, .022f});
    // Rim mounting plate, neck gusset, and under-rim braces (solidly attached to backboard)
    m.box({.992f, 3.03f, 0}, {.012f, .065f, .075f});
    m.box({1.015f, 3.045f, 0}, {.030f, .018f, .048f});
    for (float s : {-1.f, 1.f}) m.cyl({.995f, 2.98f, s * .045f}, {1.08f, 3.045f, s * .085f}, .011f, .010f, 5);
    // Rim ring (16 segments, center x=1.25, y=3.05, r=0.23)
    for (int i = 0; i < 16; i++) {
      float a = TAU * i / 16, b = TAU * (i + 1) / 16;
      m.cyl({1.25f + cosf(a) * .23f, 3.05f, sinf(a) * .23f}, {1.25f + cosf(b) * .23f, 3.05f, sinf(b) * .23f}, .012f, .012f, 6, false);
    }
    // Two-tier criss-cross NYC chain-link diamond net
    m.st = S(0xd4d7d2, M_METAL, .42f, 0, .55f);
    const int N = 12;
    for (int i = 0; i < N; i++) {
      float a0 = TAU * i / N, a1 = TAU * (i + 1) / N, am = TAU * (i + .5f) / N;
      vec3 t0{1.25f + cosf(a0) * .225f, 3.04f, sinf(a0) * .225f};
      vec3 t1{1.25f + cosf(a1) * .225f, 3.04f, sinf(a1) * .225f};
      vec3 mid{1.25f + cosf(am) * .165f, 2.84f, sinf(am) * .165f};
      vec3 b0{1.25f + cosf(a0) * .135f, 2.64f, sinf(a0) * .135f};
      vec3 b1{1.25f + cosf(a1) * .135f, 2.64f, sinf(a1) * .135f};
      m.cyl(t0, mid, .0045f, .0045f, 4, false);
      m.cyl(t1, mid, .0045f, .0045f, 4, false);
      m.cyl(mid, b0, .0045f, .0045f, 4, false);
      m.cyl(mid, b1, .0045f, .0045f, 4, false);
    }
    solid(SOL_CYL, {0, 0, 0}, {.1f, 0, .1f}, 0, 0, 3.2f, 3.2f, SF_METAL, true);
  }
  // Unified full-size 28m x 15m outdoor NYC basketball court (painted lines, 3-point arcs, and two gooseneck PR_HOOPs).
  // Assumes the asphalt slab surface is at `y`; `alongZ` rotates the court 90 deg so baselines run E-W and hoops sit N/S.
  void basketballCourt(float cx, float cz, float y, bool alongZ, bool fine) {
    if (!fine) return;
    const float ly = y + .012f;
    auto stripe = [&](float u0, float v0, float u1, float v1) {
      if (alongZ) line(cx + v0, cz + u0, cx + v1, cz + u1, .10f, 0xf0e3c9, ly);
      else line(cx + u0, cz + v0, cx + u1, cz + v1, .10f, 0xf0e3c9, ly);
    };
    stripe(0, -7.5f, 0, 7.5f);
    for (int i = 0; i < 20; i++) {
      float a = TAU * i / 20, c = TAU * (i + 1) / 20;
      stripe(1.8f * cosf(a), 1.8f * sinf(a), 1.8f * cosf(c), 1.8f * sinf(c));
      for (float du : {-8.6f, 8.6f}) stripe(du + 1.6f * cosf(a), 1.6f * sinf(a), du + 1.6f * cosf(c), 1.6f * sinf(c));
    }
    for (float s : {-1.f, 1.f}) {
      stripe(-14, 7.5f * s, 14, 7.5f * s);
      stripe(14 * s, -7.5f, 14 * s, 7.5f);
      stripe(8.6f * s, -2.4f, 8.6f * s, 2.4f);
      for (float j : {-2.4f, 2.4f}) stripe(8.6f * s, j, 14 * s, j);
      const float hu = 13.35f * s, r3 = 6.7f, arcA = 1.15f;
      for (float j : {-1.f, 1.f}) stripe(14 * s, j * r3 * sinf(arcA), hu - s * r3 * cosf(arcA), j * r3 * sinf(arcA));
      for (int i = 0; i < 18; i++) {
        float a = -arcA + (2 * arcA) * i / 18, c = -arcA + (2 * arcA) * (i + 1) / 18;
        stripe(hu - s * r3 * cosf(a), r3 * sinf(a), hu - s * r3 * cosf(c), r3 * sinf(c));
      }
      vec3 hp = alongZ ? vec3{cx, y, cz + 14.6f * s} : vec3{cx + 14.6f * s, y, cz};
      float yaw = alongZ ? (s > 0 ? -PI / 2 : PI / 2) : (s > 0 ? PI : 0);
      prop(PR_HOOP, hp, yaw);
    }
  }
  void bleacherProp() {
    MB m = mb();
    m.st = S(0x9aa4a8, M_METAL, .45f, 0, .6f);
    for (int i = 0; i < 3; i++) {
      float y = (i + 1) * .42f, z = (i - 1) * .7f;
      m.bbox({-4.f, y - .42f, z - .275f}, {4.f, y, z + .275f}, 4);
      solidBox({-4.f, y - .42f, z - .275f}, {4.f, y, z + .275f}, SF_METAL, true);
      rail({{-4.f, y + .01f, z - .275f}, {4.f, y + .01f, z - .275f}}, SF_METAL, "Bleachers");
    }
  }
  void binocularsProp() {
    MB m = mb();
    m.st = S(0x3a6a8a, M_METAL, .4f, 0, .5f);
    m.cyl({0, 0, 0}, {0, .06f, 0}, .22f, .20f, 10);
    m.cyl({0, .06f, 0}, {0, 1.15f, 0}, .07f, .06f, 8);
    m.cyl({0, 1.15f, 0}, {0, 1.38f, 0}, .09f, .08f, 8);
    m.box({.06f, 1.42f, 0}, {.22f, .09f, .14f});
    for (float s : {-.06f, .06f}) m.cyl({-.08f, 1.42f, s}, {.32f, 1.42f, s}, .045f, .055f, 8);
    solid(SOL_CYL, {0, 0, 0}, {.2f, 0, .2f}, 0, 0, 1.55f, 1.55f, SF_METAL, true);
  }
  void crashBarrelProp() {
    MB m = mb();
    m.st = S(0xf2b01a, M_PLAIN, .55f);
    m.cyl({0, 0, 0}, {0, .96f, 0}, .34f, .32f, 12);
    m.st = S(0x181818, M_RUBBER, .8f);
    m.cyl({0, .96f, 0}, {0, 1.02f, 0}, .33f, .33f, 12);
    solid(SOL_CYL, {0, 0, 0}, {.34f, 0, .34f}, 0, 0, 1.02f, 1.02f, SF_METAL, true);
  }
  void tireWallProp() {
    MB m = mb();
    m.st = S(0x1b1d1f, M_RUBBER, .9f);
    for (int i = 0; i < 5; i++)
      for (int j = 0; j < 2; j++) {
        float x = (i - 2) * .66f, y = j * .255f;
        m.cyl({x, y, 0}, {x, y + .24f, 0}, .33f, .33f, 12);
      }
    solid(SOL_BOX, {0, 0, 0}, {1.65f, 0, .34f}, 0, 0, .51f, .51f, SF_DIRT, true);
  }
  void gasPumpProp() {
    MB m = mb();
    m.st = S(0xd03020, M_CARPAINT, .35f);
    m.bbox({-.42f, 0, -.26f}, {.42f, 1.42f, .26f}, 4);
    m.st = S(0xf0eee8, M_PLAIN, .5f);
    m.bbox({-.46f, 1.42f, -.30f}, {.46f, 1.82f, .30f});
    m.st = S(0x88f0a0, M_GLOW, .2f, .7f);
    for (float s : {-.27f, .27f}) m.box({0, 1.15f, s}, {.28f, .14f, .01f});
    m.st = S(0x181818, M_RUBBER, .85f);
    m.cyl({.44f, 1.25f, 0}, {.48f, .45f, 0}, .025f, .025f, 6, false);
    solidBox({-.42f, 0, -.26f}, {.42f, 1.85f, .26f}, SF_METAL, true);
  }
  void busShelter(float x, float z, float yaw) {
    MB m = mb();
    m.X = mAt({x, CURB, z}, yaw);
    m.st = S(0x2a2e30, M_METAL, .4f, 0, .5f);
    for (float a : {-2.f, 2.f})
      for (float b : {-.6f, .6f}) m.box({a, 1.2f, b}, {.04f, 1.2f, .04f});
    m.roundBox({0, 2.46f, 0}, {2.2f, .07f, .85f}, .03f);
    m.box({0, .5f, .35f}, {1.3f, .03f, .18f});
    for (float a : {-1.f, 1.f}) m.box({a, .25f, .35f}, {.03f, .25f, .03f});
    m.box({2, 1.35f, 0}, {.06f, .95f, .62f});
    vec4 uv = tBus;
    sign(xform(m.X, {2.065f, .45f, .55f}), xdir(m.X, {0, 0, -1.1f}), {0, 1.75f, 0}, uv, .18f);
    sign(xform(m.X, {1.935f, .45f, -.55f}), xdir(m.X, {0, 0, 1.1f}), {0, 1.75f, 0}, uv, .18f);
    MB g(&glass);
    g.X = m.X;
    g.st = S(0x8fb0a8, M_PANE, .1f);
    g.quad({-2, .3f, .6f}, {2, .3f, .6f}, {2, 2.35f, .6f}, {-2, 2.35f, .6f});
    g.quad({-2, .3f, -.6f}, {-2, .3f, .6f}, {-2, 2.35f, .6f}, {-2, 2.35f, -.6f});
    vec3 f = yawDir(yaw), r{-f.z, 0, f.x}, c{x, 0, z};
    solid(SOL_BOX, c + r * .5f, {2.05f, 0, .12f}, yaw, 0, 2.6f, 2.6f, SF_METAL, true);
    solid(SOL_BOX, c + f * 2.f, {.08f, 0, .62f}, yaw, 0, 2.6f, 2.6f, SF_METAL, true);
  }
  static void cartWheel(MB &m, vec3 h, float q) {  // pressed steel disc with holes and a red hub cap, on the outer face of a tyre; q is the side
    vec3 d{0, 0, q * .006f};
    m.st = S(0xd0d4d6, M_METAL, .35f, 0, .5f);
    m.cyl(h, h + d, .185f, .18f, 24);
    m.st = S(0x18181a, M_RUBBER, .8f);
    for (int i = 0; i < 6; i++) {
      float a = TAU * i / 6;
      vec3 o{cosf(a) * .115f, sinf(a) * .115f, 0};
      m.cyl(h + o, h + o + d * 1.4f, .036f, .036f, 10);
    }
    m.st = S(0xc21d1d, M_PLAIN, .35f);
    m.cyl(h, h + d * 5, .052f, .04f, 12);
  }
  void hotdog(float x, float z, float yaw) {
    MB m = mb();
    m.X = mAt({x, CURB, z}, yaw);
    m.st = S(0xaab0b4, M_PLAIN, .28f, 0, .75f);
    m.roundBox({0, .75f, 0}, {.85f, .38f, .42f}, .03f);
    m.box({0, 1.16f, 0}, {.9f, .03f, .47f});
    m.box({-.3f, 1.26f, .1f}, {.3f, .08f, .2f});
    m.st = S(0x18181a, M_RUBBER, .8f);
    for (float s : {-.45f, .45f})
      for (float q : {-.44f, .44f}) m.cyl({s, .26f, q - .035f}, {s, .26f, q + .035f}, .26f, .26f, 24);
    for (float s : {-.45f, .45f})
      for (float q : {-1.f, 1.f}) cartWheel(m, {s, .26f, q * .474f}, q);
    for (float s : {-1.f, 1.f}) sign(xform(m.X, {-.75f * s, .5f, .425f * s}), xdir(m.X, {1.5f * s, 0, 0}), {0, .46f, 0}, tHot);
    sign(xform(m.X, {.86f, .5f, .3f}), xdir(m.X, {0, 0, -.6f}), {0, .6f, 0}, tMenu);
    m.st = S(0xb0b4b8, M_METAL, .3f, 0, .9f);
    m.cyl({.4f, 1.15f, 0}, {.4f, 2.7f, 0}, .022f, .022f, 8);
    for (int i = 0; i < 12; i++) {
      float a = TAU * i / 12, b = TAU * (i + 1) / 12;
      m.st = S(i & 1 ? 0xf5c518 : 0x2456a8, M_CLOTH);
      vec3 t{.4f, 2.75f, 0}, p{.4f + cosf(a) * 1.15f, 2.3f, sinf(a) * 1.15f}, q{.4f + cosf(b) * 1.15f, 2.3f, sinf(b) * 1.15f};
      vec3 n = norm(cross(q - t, p - t));
      uint32_t k = m.vert(t, n, {0, 0});
      m.vert(p, n, {1, 0});
      m.vert(q, n, {0, 1});
      m.tri(k, k + 1, k + 2);
      vec3 dn{0, -.14f, 0};
      m.quad(p + dn, q + dn, q, p);
    }
    for (int i = 0; i < 6; i++) {
      m.st = S(i & 1 ? 0xc21d1d : 0xe8c020, M_PLAIN, .3f);
      m.cyl({.35f + i * .08f, 1.19f, -.25f}, {.35f + i * .08f, 1.37f, -.25f}, .028f, .018f, 8);
    }
    solid(SOL_BOX, {x, 0, z}, {.9f, 0, .48f}, yaw, 0, 1.3f, 1.3f, SF_METAL, true);
    emit.push_back({3, xform(m.X, {-.3f, 1.35f, .1f})});
  }
  void dumpster(float x, float z, float yaw, unsigned c, int tag) {  // low two-yard container, both long rims can be ground
    const float by = ground(x, z, 2).y, H = 1.0f;
    MB m = mb();
    m.X = mAt({x, by, z}, yaw);
    m.st = S(c, M_METAL, .6f);
    for (float s : {-1.f, 1.f}) {
      m.quad({-1.f * s, .13f, .72f * s}, {1.f * s, .13f, .72f * s}, {1.05f * s, H - .06f, .8f * s}, {-1.05f * s, H - .06f, .8f * s});
      for (float q : {-.7f, 0.f, .7f}) m.box({q, .54f, .765f * s}, {.04f, .40f, .035f});
      sign(xform(m.X, {-.62f * s, .2f, .815f * s}), xdir(m.X, {1.24f * s, 0, 0}), {0, .52f, 0}, tTags[(tag + (s > 0 ? 0 : 2)) & 7]);
      m.box({1.08f * s, .72f, 0}, {.05f, .05f, .5f});
    }
    m.box({0, .53f, 0}, {1.02f, .40f, .72f});
    m.st = S(0x8a9094, M_METAL, .4f, 0, .6f);
    for (float s : {-1.f, 1.f}) m.box({0, H - .03f, .8f * s}, {1.08f, .03f, .035f});
    m.st = S(0x1c1e1e, M_PLAIN, .6f);
    for (float s : {-.53f, .53f}) m.box({s, H - .035f, 0}, {.51f, .03f, .765f});
    m.st = S(0x18181a, M_RUBBER, .7f);
    for (float a : {-.8f, .8f})
      for (float b : {-.55f, .55f}) m.cyl({a, .08f, b - .04f}, {a, .08f, b + .04f}, .08f, .08f, 8);
    solid(SOL_BOX, {x, 0, z}, {1.05f, 0, .8f}, yaw, 0, by + H, by + H, SF_METAL, true);
    vec3 f = yawDir(yaw), r{-f.z, 0, f.x}, k{x, by + H + .005f, z};
    for (float s : {-.8f, .8f}) rail({k + r * s - f * 1.05f, k + r * s + f * 1.05f}, SF_METAL, "Dumpster");
  }
  void manhole(float x, float z, bool steam) {
    MB m = mb();
    m.st = S(0x3a3634, M_METAL, .55f, 0, .6f);
    m.cyl({x, .001f, z}, {x, .008f, z}, .42f, .42f, 24);
    m.st = S(0x24211f, M_METAL, .7f, 0, .4f);
    for (int i = -3; i <= 3; i++)
      for (int j = -3; j <= 3; j++)
        if (i * i + j * j < 11) m.box({x + i * .1f, .009f, z + j * .1f}, {.03f, .004f, .03f});
    if (steam) emit.push_back({2, {x, .02f, z}});
  }
  void steamStack(float x, float z) {
    MB m = mb();
    m.X = mAt({x, 0, z});
    for (int i = 0; i < 7; i++) {
      m.st = S(i & 1 ? 0xf2efe8 : 0xf06a14, M_PLAIN, .5f);
      float a = i * .42f, b = a + .42f;
      m.cyl({0, a, 0}, {0, b, 0}, .27f, .27f, 18, i == 6);
    }
    m.st = S(0xf06a14, M_PLAIN);
    m.cyl({0, 0, 0}, {0, .06f, 0}, .5f, .42f, 18);
    solid(SOL_CYL, {x, 0, z}, {.3f, 0, .3f}, 0, 0, 3, 3, SF_METAL, true);
    emit.push_back({2, {x, 2.95f, z}});
  }
  void subway(float x0, float x1, float z0, float z1) {  // stair opening runs along x, entered from the west end
    MB m = mb();
    float y = CURB;
    m.st = S(0x6a6a66, M_STONE, .8f, 0, .1f);
    m.quad({x0, -3, z0}, {x1, -3, z0}, {x1, y, z0}, {x0, y, z0});
    m.quad({x1, -3, z1}, {x0, -3, z1}, {x0, y, z1}, {x1, y, z1});
    m.quad({x1, -3, z0}, {x1, -3, z1}, {x1, y, z1}, {x1, y, z0});
    m.st = S(0x8a8a84, M_SIDEWALK, .8f);
    int n = 16;
    for (int i = 0; i < n; i++) {
      float xa = lerp(x0, x1, (float)i / n), h = y - (i + 1) * .19f;
      m.bbox({xa, h - .3f, z0}, {xa + (x1 - x0) / n + .02f, h, z1}, 4);
    }
    Finish gr = S(0x1f5a3c, M_METAL, .42f);
    m.st = gr;
    auto side = [&](vec3 a, vec3 b, const char *nm) {
      vec3 d = norm(b - a);
      float L = len(b - a);
      m.st = S(0x9a9488, M_STONE, .8f, 0, .4f);
      mat4 X = mTrans((a + b) * .5f) * mQuat(qbasis(d, {0, 1, 0}));
      m.X = X;
      m.box({0, .1f, 0}, {L * .5f + .08f, .1f, .09f});
      m.st = gr;
      m.box({0, .98f, 0}, {L * .5f + .06f, .035f, .045f});
      m.box({0, .32f, 0}, {L * .5f, .02f, .02f});
      int k = (int)(L / .14f);
      for (int i = 0; i <= k; i++) m.box({-L * .5f + L * i / k, .62f, 0}, {.009f, .34f, .009f});
      for (int i = 0; i <= 3; i++) m.box({-L * .5f + L * i / 3, .55f, 0}, {.035f, .5f, .035f});
      m.X = mat4();
      vec3 u{0, 1.015f, 0};
      solid(SOL_BOX, (a + b) * .5f, {L * .5f, 0, .07f}, atan2f(d.z, d.x), 0, a.y + 1.01f, a.y + 1.01f, SF_METAL, true);
      rail({a + u, b + u}, SF_METAL, nm);
    };
    side({x0, y, z0}, {x1, y, z0}, "Subway Rail");
    side({x0, y, z1}, {x1, y, z1}, "Subway Rail");
    side({x1, y, z0}, {x1, y, z1}, "Subway Rail");
    solid(SOL_BOX, {(x0 + x1) * .5f, 0, (z0 + z1) * .5f}, {(x1 - x0) * .5f, 0, (z1 - z0) * .5f}, 0, 0, y + .96f, y + .96f, SF_WOOD, true);
    for (int i = 0; i < 4; i++) {
      float a = lerp(x0 + .06f, x1 - .06f, i * .25f), b = lerp(x0 + .06f, x1 - .06f, (i + 1) * .25f) - .015f;
      m.st = S(rgb(i % 2 ? 0xb8905c : 0xa88250), M_PLY, .6f);
      m.bbox({a, y + .925f, z0 + .05f}, {b, y + .945f + (i % 2) * .015f, z1 - .05f});
    }
    m.st = S(0x7a5a38, M_WOOD, .9f);
    for (float x = x0 + .3f; x < x1; x += 1.2f) m.bbox({x, y + .84f, z0 + .05f}, {x + .09f, y + .925f, z1 - .05f});  // boarded over while the station is closed
    for (float z : {z0, z1}) {
      m.st = gr;
      m.cyl({x0, y, z}, {x0, y + 2.6f, z}, .06f, .05f, 10);
      m.st = S(0x5cff9a, M_GLOW, .4f, .10f);
      m.ball({x0, y + 2.78f, z}, {.2f, .2f, .2f}, 18, 12);
      m.st = gr;
      m.cyl({x0, y + 2.56f, z}, {x0, y + 2.62f, z}, .12f, .12f, 12);
    }
    {
      float zc = (z0 + z1) * .5f;
      m.st = S(0xd8dcd4, M_CARPAINT, .3f);
      m.bbox({x1 - .06f, -2.9f, z0}, {x1 - .02f, -.9f, z1});
      m.st = S(0x1f5a3c, M_CARPAINT, .3f);
      m.bbox({x1 - .07f, -1.25f, z0}, {x1 - .05f, -1.1f, z1});
      m.st = S(0x0a0a0c, M_PLAIN);
      m.bbox({x1 - .08f, -2.9f, zc - .5f}, {x1 - .05f, -1.35f, zc + .5f});
      m.st = S(0xfff0c8, M_GLOW, .5f, .2f);
      m.box({x1 - .35f, -.75f, zc}, {.05f, .03f, .3f});
    }
    {
      auto ch = sag({x0, y + .92f, z0}, {x0, y + .92f, z1}, .10f, 10);
      m.st = S(0xb8bcc0, M_METAL, .35f, 0, .8f);
      for (int i = 0; i < 10; i++) m.cyl(ch[i], ch[i + 1], .014f, .014f, 5, false);
      decal(m, {x0 - .02f, y + .30f, z0 + .42f}, {0, 0, z1 - z0 - .84f}, {0, .52f, 0}, tShuttle);
      m.st = S(0x8a8e92, M_METAL, .5f);
      m.bbox({x0 - .015f, y + .28f, z0 + .40f}, {x0 + .01f, y + .84f, z1 - .40f});
      solidBox({x0 - .05f, 0, z0}, {x0 + .05f, y + .95f, z1}, SF_METAL, true);
    }
    m.st = S(0x141414, M_METAL, .5f);
    m.bbox({x0 - .03f, y + 1.95f, z0}, {x0 + .03f, y + 2.35f, z1});
    sign({x0 - .035f, y + 1.97f, z0}, {0, 0, z1 - z0}, {0, .36f, 0}, tMetro, .10f);
    sign({x0 + .035f, y + 1.97f, z1}, {0, 0, z0 - z1}, {0, .36f, 0}, tMetro, .10f);
  }
  void boombox(vec3 p, float yaw) {
    MB m = mb();
    m.X = mAt(p, yaw);
    m.st = S(0x24262a, M_METAL, .4f, 0, .3f);
    m.roundBox({0, .17f, 0}, {.36f, .16f, .1f}, .02f);
    for (float s : {-.22f, .22f}) {
      m.st = S(0x9aa0a6, M_METAL, .3f, 0, .9f);
      m.cyl({s, .15f, .1f}, {s, .15f, .115f}, .115f, .115f, 18);
      m.st = S(0x101012, M_CLOTH);
      m.cyl({s, .15f, .112f}, {s, .15f, .12f}, .095f, .095f, 18);
    }
    m.st = S(0xc8ccd0, M_METAL, .3f, 0, .9f);
    m.box({0, .13f, .1f}, {.08f, .06f, .012f});
    m.box({0, .28f, .1f}, {.3f, .02f, .01f});
    std::vector<vec3> h{{-.3f, .33f, 0}, {-.3f, .43f, 0}, {.3f, .43f, 0}, {.3f, .33f, 0}};
    m.tube(h, .014f, 6);
    m.cyl({.3f, .33f, -.05f}, {.55f, .85f, -.05f}, .005f, .004f, 5);
  }

  // ---- block-party dressing and kerb clutter ----
  static std::vector<vec3> sag(vec3 a, vec3 b, float drop, int n) {
    std::vector<vec3> p;
    for (int i = 0; i <= n; i++) {
      float t = (float)i / n;
      p.push_back(lerp(a, b, t) - vec3{0, drop * 4 * t * (1 - t), 0});
    }
    return p;
  }
  void wire(const std::vector<vec3> &p, float r, unsigned c = 0x15161a) {
    MB m = mb();
    m.st = S(c, M_PLAIN, .7f);
    for (size_t i = 0; i + 1 < p.size(); i++) m.cyl(p[i], p[i + 1], r, r, 4, false);
  }
  void stringLights(vec3 a, vec3 b, float drop) {
    int n = std::max(6, (int)(len(b - a) / .62f));
    auto p = sag(a, b, drop, n);
    wire(p, .010f);
    MB m = mb();
    static const unsigned c[] = {0xffc870, 0xffc870, 0xff6a5a, 0xffc870, 0x70c8ff, 0xffc870, 0x9aff8a};
    for (int i = 1; i < n; i++) {
      m.st = S(0x202020, M_PLAIN);
      m.box(p[i] - vec3{0, .03f, 0}, {.012f, .025f, .012f}, 12);
      m.st = S(c[i % 7], M_GLOW, .4f, .12f);
      m.ball(p[i] - vec3{0, .09f, 0}, {.036f, .046f, .036f}, 6, 4);
    }
  }
  void pennants(vec3 a, vec3 b, float drop, int seed) {
    int n = std::max(6, (int)(len(b - a) / .42f));
    auto p = sag(a, b, drop, n);
    wire(p, .008f, 0xe8e4d8);
    MB m = mb();
    Rng r(seed);
    static const unsigned c[] = {0xe5186f, 0xf7b32b, 0x1f8fb0, 0xf26430, 0x7a50e0, 0x3fae5a};
    vec3 d = norm(b - a), s = norm(cross(d, vec3{0, 1, 0}));
    for (int i = 0; i < n; i++) {
      m.st = S(c[(i + seed) % 6], M_CLOTH, .9f);
      vec3 q = lerp(p[i], p[i + 1], .08f), w = lerp(p[i], p[i + 1], .92f), t = (q + w) * .5f - vec3{0, .42f, 0} + s * r.r(-.12f, .12f),
           nn = norm(cross(w - q, t - q));
      uint32_t k = m.vert(q, nn, {0, 0});
      m.vert(w, nn, {1, 0});
      m.vert(t, nn, {.5f, 1});
      m.tri(k, k + 1, k + 2);
    }
  }
  // Vinyl banner hung between two cables, printed on both sides. a = lower left corner for a viewer facing it, r = width vector.
  void banner(vec3 a, vec3 r, float h, vec4 uv) {
    MB m = mb();
    vec3 n = norm(cross(r, vec3{0, 1, 0}));
    for (float s : {1.f, -1.f}) {
      m.st = S({1, 1, 1}, M_SIGN, .6f, .02f);
      size_t base = m.out->v.size();
      patch(
          m, 24, 2,
          [&](float u, float v) {
            float k = s > 0 ? u : 1 - u;
            return a + r * k + vec3{0, h * v, 0} + n * (.07f * sinf(k * 17) * (1 - v * .6f) + s * .006f);
          },
          uv);
      for (int j = 0; j < 3; j++)
        for (int i = 1; i < 24; i++)
          m.out->v[base + 25*j + i].c[3] = MB::b8(1 - .55f * sinf(PI*i/24) * (1 - j*.5f));
    }
  }
  void sneakers(vec3 p, unsigned c, int seed) {
    MB m = mb();
    Rng rr(seed);
    m.st = S(0xe8e4d8, M_CLOTH);
    for (float s : {-1.f, 1.f}) {
      float drop = .38f + (s > 0 ? .10f : 0);
      vec3 q = p + vec3{0, -drop, s * .06f};
      m.st = S(0xe8e4d8, M_CLOTH);
      m.cyl(p, q, .006f, .006f, 4, false);
      m.X = mTrans(q) * mYaw(rr.r(0, 6)) * mQuat(qaxis({0, 0, 1}, -1.15f));
      m.st = S(c, M_CLOTH, .7f);
      Ring b[] = {{{-.04f, -.03f, 0}, {.05f, 0, 0}, {0, 0, .042f}, rgb(c)},
                  {{-.03f, -.10f, 0}, {.06f, 0, 0}, {0, 0, .045f}, rgb(c)},
                  {{.02f, -.15f, 0}, {.11f, 0, 0}, {0, 0, .048f}, rgb(c)},
                  {{.025f, -.175f, 0}, {.12f, 0, 0}, {0, 0, .048f}, rgb(c)}};
      m.loft(b, 4, 10);
      m.st = S(0xf4f0e6, M_PLAIN, .5f);
      m.box({.025f, -.19f, 0}, {.13f, .016f, .05f});
      m.X = mat4();
    }
  }
  void meter(float x, float z, float yaw) {
    MB m = mb();
    m.X = mAt({x, CURB, z}, yaw);
    m.st = S(0x8d9396, M_METAL, .45f, 0, .7f);
    m.cyl({0, 0, 0}, {0, 1.12f, 0}, .032f, .032f, 8, false);
    m.cyl({0, 0, 0}, {0, .03f, 0}, .07f, .06f, 10);
    m.st = S(0x6a7074, M_METAL, .4f, 0, .6f);
    m.roundBox({0, 1.22f, 0}, {.065f, .10f, .085f}, .02f);
    m.st = S(0x9aa4a8, M_METAL, .3f, 0, .8f);
    m.cyl({-.055f, 1.32f, 0}, {.055f, 1.32f, 0}, .086f, .086f, 14);
    for (float s : {-1.f, 1.f}) decal(m, {.058f * s, 1.29f, .05f * s}, {0, 0, -.10f * s}, {0, .09f, 0}, tMeter);
    solid(SOL_CYL, {x, 0, z}, {.045f, 0, .045f}, 0, 0, CURB + 1.4f, CURB + 1.4f, SF_METAL, true);
  }
  // Use the same curb slot, breakaway mass and low collision box as a pile of bags.
  void curbDelivery(int kind) {
    MB m = mb();
    solid(SOL_BOX, {}, {.55f * 1.35f + .12f, 0, .55f * .55f + .18f}, 0, 0, .42f, .42f, SF_CONCRETE, true);
    if (kind == PR_GARMENT_RACK) {
      Finish steel = S(0x999993, M_METAL, .34f, 0, .75f);
      m.st = steel;
      m.box({0, 1.54f, 0}, {.74f, .018f, .018f});
      m.box({0, .15f, 0}, {.67f, .014f, .014f});
      for (float x : {-.67f, .67f}) {
        m.st = steel;
        m.box({x, .83f, 0}, {.018f, .71f, .018f});
        m.box({x, .11f, 0}, {.03f, .025f, .32f});
        m.st = S(0x232429, M_RUBBER);
        for (float z : {-.26f, .26f}) m.cyl({x-.025f,.055f,z}, {x+.025f,.055f,z}, .055f, .055f, 6);
      }
      static constexpr unsigned coats[] = {0x343338, 0x262a3b, 0x925745, 0xb19c7a, 0x5d5654};
      for (int i = 0; i < 13; i++) {
        float x = -.56f + i * .092f, y = .4f + .065f * (i % 3);
        m.st = steel;
        m.box({x, 1.48f, 0}, {.008f,.07f,.008f});
        m.st = S(coats[i / 3], M_CLOTH, .92f);
        m.bbox({x-.043f, y, -.21f}, {x+.043f, 1.41f, .21f});
        for (float s : {-1.f,1.f}) m.box({x, 1.03f, s*.227f}, {.035f,.31f,.04f});
      }
    } else {
      bool papers = kind == PR_NEWS_BUNDLES;
      for (int i = 0; i < 3; i++) {
        float h = papers ? .14f : .30f;
        for (int j = 0; j < (i == 1 ? 2 : 1); j++) {
          m.X = mAt({(i-1)*.52f, h*(j+.5f), i == 1 ? .07f : -.06f}, .09f*(i-j));
          m.st = S(papers ? 0xbfb9ab : 0x9b7855, M_PLAIN, .95f);
          m.box({}, {.24f,h*.5f,.19f});
          if (papers) {
            decal(m, {-.23f,h*.5f+.002f,.18f}, {.46f,0,0}, {0,0,-.36f}, tMags);
          } else {
            m.st = S(0xe4ddbb);
            m.box({.11f,0,.191f}, {.075f,.045f,.002f});
          }
          m.st = S(papers ? 0x494941 : 0xc3a372);
          for (float x : {-.14f,.14f}) m.box({x,0,0}, {.009f,h*.5f+.004f,.194f});
        }
      }
    }
  }
  void garbage(float x, float z, int n, int seed, float r0 = .55f) {  // black bags heaped at the kerb, plus a broken-down box
    MB m = mb();
    Rng r(seed);
    float by = ground(x, z, 1).y;
    for (int i = 0; i < n; i++) {
      float a = r.r(0, TAU), d = i < n * 2 / 3 ? r.r(.1f, r0) : r.r(0, .2f), s = r.r(.20f, .30f), y = by + (i < n * 2 / 3 ? 0 : .30f);
      vec3 c{x + cosf(a) * d * 1.3f, y, z + sinf(a) * d * .55f};
      vec3 col = rgb(r.chance(.75f) ? 0x17181b : r.chance(.5f) ? 0xd8d8d2 : 0x2c4a7a);
      m.X = mAt(c, r.r(0, 6));
      m.st = S(col, M_PLAIN, .28f);
      float ph = r.r(0, 6);
      patch(m, 12, 7, [&](float u, float v) {
        float t = u * TAU, h = v < .82f ? sinf(v / .82f * PI * .86f + .12f) : lerp(.30f, .10f, (v - .82f) / .10f) + (v > .93f ? .12f : 0.f),
              w = 1 + .10f * sinf(t * 3 + ph) + .07f * sinf(t * 7 + ph + v * 5);
        return vec3{cosf(t) * h * s * w, s * 1.75f * powf(v, .85f), sinf(t) * h * s * w};
      });
      m.X = mat4();
    }
    if (r.chance(.8f)) {
      m.X = mAt({x + r0 * 1.5f, by, z}, r.r(-.4f, .4f)) * mQuat(qaxis({0, 0, 1}, .28f));
      m.st = S(0xa87c4c, M_PLAIN, .9f);
      m.box({0, .32f, 0}, {.03f, .32f, .30f});
      m.st = S(0xc8a878, M_PLAIN, .9f);
      m.box({.032f, .32f, 0}, {.002f, .32f, .025f});
      m.X = mat4();
    }
    solid(SOL_BOX, {x, 0, z}, {r0 * 1.35f + .12f, 0, r0 * .55f + .18f}, 0, 0, by + .42f, by + .42f, SF_CONCRETE, true);
  }
  void crate(MB &m, vec3 p, float yaw, unsigned c, int fill = 0) {  // milk crate; fill 1 records, 2 fruit
    mat4 X = m.X;
    m.X = X * mAt(p, yaw);
    m.st = S(c, M_PLAIN, .5f);
    const float h = .14f, w = .165f;
    for (float s : {-1.f, 1.f}) {
      m.box({0, h, s * w}, {w, .02f, .007f});
      m.box({s * w, h, 0}, {.007f, .02f, w});
      for (float y : {.025f, h * 2 - .02f}) {
        m.box({0, y, s * w}, {w, .022f, .008f});
        m.box({s * w, y, 0}, {.008f, .022f, w});
      }
      for (int i = -2; i <= 2; i++) {
        m.box({i * w * .49f, h, s * w}, {.012f, h, .007f}, 12);
        m.box({s * w, h, i * w * .49f}, {.007f, h, .012f}, 12);
      }
    }
    m.box({0, .012f, 0}, {w, .010f, w});
    Rng r((int)(p.x * 31 + p.z * 17 + p.y * 7) + 9);
    static const unsigned rc[] = {0xd8301f, 0xf5c518, 0x1f5fae, 0xf4f0e4, 0x1a7a3c, 0x222228, 0xe5186f};
    if (fill == 1)
      for (int i = 0; i < 9; i++) {
        m.st = S(rc[r.i(7)], M_PLAIN, .6f);
        m.box({-.13f + i * .032f, .19f, 0}, {.008f, .155f, .15f});
      }
    if (fill == 2) {
      static const unsigned fc[] = {0xe8861c, 0xc21d1d, 0x7ab040, 0xf2c230};
      unsigned q = fc[r.i(4)];
      for (int i = 0; i < 9; i++) {
        m.st = S(rgb(q) * r.r(.85f, 1.1f), M_PLAIN, .45f);
        m.ball({-.10f + (i % 3) * .10f, .25f + r.r(0, .03f), -.10f + (i / 3) * .10f}, {.055f, .052f, .055f}, 8, 5);
      }
    }
    m.X = X;
  }
  void bikeRack(float x, float z, float yaw, int bikes) {
    MB m = mb();
    m.X = mAt({x, CURB, z}, yaw);
    static const unsigned fc[] = {0xd8301f, 0x2f8fd0, 0x3a3e42};
    for (int i = 0; i < 3; i++) {
      float q = (i - 1) * .75f;
      m.st = S(0x9aa0a4, M_METAL, .35f, 0, .85f);
      std::vector<vec3> a;
      for (int k = 0; k <= 8; k++) {
        float t = PI * k / 8;
        a.push_back({q, .62f + sinf(t) * .24f, -cosf(t) * .24f});
      }
      a.insert(a.begin(), {q, 0, -.24f});
      a.push_back({q, 0, .24f});
      m.tube(a, .024f, 7);
      if (i >= bikes) continue;
      // a locked ten-speed leaning on the hoop
      mat4 X = m.X;
      m.X = X * mTrans({q + .10f, 0, 0}) * mYaw(PI / 2) * mQuat(qaxis({1, 0, 0}, .13f));
      m.st = S(0x18181a, M_RUBBER, .8f);
      for (float w : {-.50f, .52f}) {
        vec3 o{w, .33f, 0};
        for (int k = 0; k < 18; k++) {
          float s = TAU * k / 18, t = TAU * (k + 1) / 18;
          m.st = S(0x18181a, M_RUBBER, .8f);
          m.cyl(o + vec3{cosf(s) * .32f, sinf(s) * .32f, 0}, o + vec3{cosf(t) * .32f, sinf(t) * .32f, 0}, .014f, .014f, 5, false);
          m.st = S(0xb8bcc0, M_METAL, .3f, 0, .9f);
          if (k % 2 == 0) m.cyl(o, o + vec3{cosf(s) * .30f, sinf(s) * .30f, 0}, .0025f, .0025f, 3, false);
        }
        m.cyl(o - vec3{0, 0, .05f}, o + vec3{0, 0, .05f}, .02f, .02f, 6);
      }
      m.st = S(fc[i], M_CARPAINT, .3f);
      vec3 bb{-.06f, .29f, 0}, st{-.17f, .80f, 0}, hd{.35f, .78f, 0}, rw{-.50f, .33f, 0}, fw{.52f, .33f, 0};
      m.cyl(bb, st, .015f, .015f, 6);
      m.cyl(st - vec3{0, .05f, 0}, hd, .015f, .015f, 6);
      m.cyl(bb, hd - vec3{0, .08f, 0}, .017f, .017f, 6);
      m.cyl(bb, rw, .010f, .010f, 5);
      m.cyl(st - vec3{0, .05f, 0}, rw, .009f, .009f, 5);
      m.cyl(hd + vec3{.0f, .06f, 0}, fw, .012f, .011f, 5);
      m.st = S(0x18181a, M_RUBBER, .7f);
      m.roundBox(st + vec3{-.02f, .06f, 0}, {.12f, .022f, .05f}, .018f);
      vec3 hb = hd + vec3{.03f, .10f, 0};
      m.cyl(hb - vec3{0, 0, .20f}, hb + vec3{0, 0, .20f}, .012f, .012f, 6);
      for (float s : {-.20f, .20f}) m.tube({hb + vec3{0, 0, s}, hb + vec3{.10f, -.02f, s}, hb + vec3{.09f, -.13f, s}, hb + vec3{0, -.15f, s}}, .012f, 5);
      m.st = S(0x8a9094, M_METAL, .3f, 0, .9f);
      m.cyl(bb - vec3{0, 0, .035f}, bb + vec3{0, 0, .012f}, .09f, .09f, 14);
      m.cyl(bb + vec3{-.12f, -.12f, .06f}, bb + vec3{.12f, .12f, -.06f}, .010f, .010f, 4);
      m.st = S(0xf2c21a, M_RUBBER, .6f);
      std::vector<vec3> lk;
      for (int k = 0; k <= 9; k++) {
        float t = TAU * k / 9;
        lk.push_back({-.02f + cosf(t) * .11f, .62f + sinf(t) * .11f, -.05f + sinf(t * 2) * .03f});
      }
      m.tube(lk, .011f, 5);
      m.X = X;
    }
    solid(SOL_BOX, {x, 0, z}, {.85f, 0, bikes ? .55f : .28f}, yaw, 0, CURB + .88f, CURB + .88f, SF_METAL, true);
  }
  // ---- fixtures of the wider city, built at the origin with y = 0 on the sidewalk ----
  void signPost() {
    MB m = mb();
    m.st = S(0x5a625e, M_METAL, .55f, 0, .4f);
    m.box({0, 1.3f, 0}, {.022f, 1.3f, .03f}, 4);
    for (float s : {-1.f, 1.f}) {
      decal(m, {.026f * s, 1.95f, .155f * s}, {0, 0, -.31f * s}, {0, .45f, 0}, tNoPark);
    }
    solid(SOL_CYL, {0, 0, 0}, {.05f, 0, .05f}, 0, 0, 2.6f, 2.6f, SF_METAL, true);
  }
  // Three metres of sidewalk shed. The wall is at x = 0, the road beyond x = 4.
  void shedBay() {
    MB m = mb();
    Finish pipe = S(0x9aa0a0, M_METAL, .5f, 0, .7f);
    m.st = pipe;
    for (float x : {.35f, 3.6f})
      for (float z : {-1.5f, 1.5f}) {
        m.cyl({x, 0, z}, {x, 2.95f, z}, .045f, .045f, 7, false);
        m.box({x, .03f, z}, {.12f, .03f, .12f}, 4);
        solid(SOL_CYL, {x, 0, z}, {.07f, 0, .07f}, 0, 0, 2.95f, 2.95f, SF_METAL, true);
      }
    m.cyl({3.6f, 1.9f, -1.5f}, {3.6f, 2.9f, 1.5f}, .022f, .022f, 5, false);
    m.cyl({3.6f, 2.9f, -1.5f}, {3.6f, 1.9f, 1.5f}, .022f, .022f, 5, false);
    for (float x : {.35f, 2.f, 3.6f}) m.box({x, 2.92f, 0}, {.05f, .07f, 1.5f}, 48);
    m.st = S(0x6a4c2e, M_WOOD, .9f);
    m.bbox({.1f, 3.0f, -1.5f}, {3.85f, 3.14f, 1.5f}, 48);
    solidBox({.1f, 3.0f, -1.5f}, {3.85f, 3.14f, 1.5f}, SF_WOOD);
    m.st = S(0x2f5a8a, M_PLY, .8f);
    m.bbox({3.8f, 3.14f, -1.5f}, {3.86f, 4.15f, 1.5f}, 4 | 48);
    decal(m, {3.87f, 3.3f, 1.35f}, {0, 0, -2.7f}, {0, .64f, 0}, tShed);
    m.st = S(0xffe2b0, M_GLOW, .5f, .4f);
    m.box({2, 2.82f, 0}, {.05f, .03f, .3f});
  }
  void newsstand() {  // kiosk facing +x with a wall of magazines under a raised shutter
    MB m = mb();
    m.st = S(0x24453a, M_METAL, .5f, 0, .2f);
    m.bbox({-.95f, 0, -1.9f}, {-.85f, 2.5f, 1.9f});
    for (float z : {-1.9f, 1.8f}) m.bbox({-.95f, 0, z}, {.75f, 2.5f, z + .1f});
    m.bbox({-1.05f, 2.5f, -2.0f}, {1.0f, 2.62f, 2.0f});
    m.st = S(0x1c342c, M_METAL, .5f);
    m.quad({.75f, 2.4f, 1.9f}, {.75f, 2.4f, -1.9f}, {1.65f, 2.75f, -1.9f}, {1.65f, 2.75f, 1.9f});
    m.st = S(0x5a4a38, M_WOOD, .8f);
    m.bbox({-.85f, 0, -1.8f}, {.6f, .85f, 1.8f}, 4);
    decal(m, {-.6f, .87f, 1.78f}, {0, 0, -3.56f}, {0, 1.6f, 0}, tMags, .045f);
    m.st = S(0x2a221c, M_WOOD, .8f);
    for (int j = 0; j < 5; j++) m.bbox({-.6f, .87f + j * .32f, -1.8f}, {-.56f, .89f + j * .32f, 1.8f}, 48);
    m.st = S(0x3a2a20, M_CLOTH, .9f);
    m.box({-.35f, 1.35f, .1f}, {.14f, .32f, .24f}, 4);
    m.st = S(0x8a5a40, M_SKIN, .7f);
    m.ball({-.33f, 1.84f, .1f}, {.115f, .14f, .105f}, 10, 8);
    m.st = S(0x1c2430, M_CLOTH, .9f);
    m.ball({-.35f, 1.92f, .1f}, {.125f, .085f, .115f}, 10, 6);
    Rng r(5);
    for (int i = 0; i < 6; i++) {
      float z = 1.5f - i * .6f;
      m.st = S(0xd8d4c8, M_PLAIN, .9f);
      m.bbox({.15f, .85f, z - .4f}, {.5f, .85f + r.r(.06f, .2f), z}, 4);
    }
    for (int i = 0; i < 2; i++) {
      vec4 u = tMags;
      float t = (u.w - u.y) * .2f;
      u.y += t * (2 + i);
      u.w = u.y + t;
      decal(m, {.612f, .12f + i * .36f, 1.7f}, {0, 0, -3.4f}, {0, .33f, 0}, u);
    }
    decal(m, {1.655f, 2.66f, 1.6f}, {0, 0, -3.2f}, {0, .3f, 0}, tNewsTop, .1f);
    for (float s : {-1.f, 1.f}) decal(m, {s > 0 ? -.8f : .6f, .4f, 1.905f * s}, {1.4f * s, 0, 0}, {0, 1.9f, 0}, tBus, .1f);
    m.st = S(0xffe2b0, M_GLOW, .5f, .3f);
    m.box({.3f, 2.46f, 0}, {.05f, .02f, 1.2f});
    solidBox({-.95f, 0, -1.9f}, {.65f, 2.6f, 1.9f}, SF_METAL);
  }
  void foodCart() {  // coffee and doughnuts out of a steel box on wheels; the hatch is on -z
    MB m = mb();
    m.st = S(0xaab0b4, M_PLAIN, .28f, 0, .75f);
    m.bbox({-1.25f, .35f, -.7f}, {1.25f, 1.05f, .7f});
    m.bbox({-1.25f, 1.05f, .5f}, {1.25f, 2.15f, .7f});
    for (float x : {-1.25f, 1.05f}) m.bbox({x, 1.05f, -.7f}, {x + .2f, 2.15f, .5f});
    m.st = S(0xb8bcc0, M_METAL, .3f, 0, .9f);
    m.bbox({-1.32f, 2.15f, -.76f}, {1.32f, 2.24f, .76f});
    m.quad({1.2f, 2.12f, -.72f}, {-1.2f, 2.12f, -.72f}, {-1.2f, 2.45f, -1.35f}, {1.2f, 2.45f, -1.35f});
    m.st = S(0x18181a, M_RUBBER, .8f);
    for (float x : {-.75f, .75f})
      for (float z : {-.66f, .6f}) m.cyl({x, .27f, z}, {x, .27f, z + .08f}, .27f, .27f, 24);
    for (float x : {-.75f, .75f}) {
      cartWheel(m, {x, .27f, -.66f}, -1);
      cartWheel(m, {x, .27f, .68f}, 1);
    }
    m.st = S(0xc8b48c, M_PLAIN, .6f, .05f);
    m.quad({1.05f, 1.06f, .49f}, {-1.05f, 1.06f, .49f}, {-1.05f, 2.14f, .49f}, {1.05f, 2.14f, .49f});
    static const unsigned dc[] = {0xc88a44, 0x6a3a1c, 0xf28ab0, 0xe0a050};
    for (int j = 0; j < 2; j++) {
      m.st = S(0xa8acae, M_METAL, .3f, 0, .8f);
      m.box({-.2f, 1.2f + j * .28f, -.45f + j * .12f}, {.75f, .01f, .16f});
      for (int i = 0; i < 9; i++)
        for (int k = 0; k < 2; k++) {
          m.st = S(dc[(i + j + k) % 4], M_PLAIN, .6f);
          m.cyl({-.85f + i * .165f, 1.215f + j * .28f, -.52f + j * .12f + k * .14f}, {-.85f + i * .165f, 1.25f + j * .28f, -.52f + j * .12f + k * .14f}, .06f,
                .055f, 7);
        }
    }
    m.st = S(0x9aa0a4, M_METAL, .25f, 0, .95f);
    m.cyl({.8f, 1.05f, -.3f}, {.8f, 1.6f, -.3f}, .14f, .14f, 12);
    decal(m, {1.2f, .42f, -.71f}, {-2.4f, 0, 0}, {0, .58f, 0}, tCoffee, .04f);
    decal(m, {-1.2f, 1.2f, .71f}, {2.4f, 0, 0}, {0, .58f, 0}, tCoffee, .04f);
    solid(SOL_BOX, {0, 0, 0}, {1.28f, 0, .72f}, 0, 0, 2.2f, 2.2f, SF_METAL, true);
    emit.push_back({3, {.8f, 1.7f, -.3f}});
  }
  void roundPlanter() {
    MB m = mb();
    m.st = S(0x9a948a, M_STONE, .8f, 0, 1);
    lathe(m, {0, 0, 0}, {0, 1, 0}, {{.34f, 0}, {.5f, .5f}, {.54f, .5f}, {.54f, .6f}, {.44f, .6f}, {.42f, .54f}, {0, .54f}}, 14);
    Rng r(3);
    foliage(m, {0, .85f, 0}, {.42f, .34f, .42f}, 60, r, .15f, .25f);
    solid(SOL_CYL, {0, 0, 0}, {.52f, 0, .52f}, 0, 0, .6f, .6f, SF_CONCRETE, true);
  }
  void vent(vec3 p, float yaw) {
    MB m = mb();
    m.X = mAt(p, yaw);
    m.st = S(0x1a1b1c, M_METAL, .7f);
    m.quad({-1.5f, .006f, .55f}, {1.5f, .006f, .55f}, {1.5f, .006f, -.55f}, {-1.5f, .006f, -.55f});
    m.st = S(0x6a6e6e, M_METAL, .5f, 0, .5f);
    for (int i = 0; i <= 20; i++) m.bbox({-1.5f + i * .148f, .006f, -.55f}, {-1.46f + i * .148f, .016f, .55f}, 4 | 48);
    for (float z : {-.57f, 0.f, .55f}) m.bbox({-1.5f, .006f, z}, {1.5f, .018f, z + .03f}, 4);
  }
  // Subway stairs at a corner: steps go down along +x between green railings, shut by a folding gate. p is the middle, at the kerb side. The street next to it
  // names the station.
  void station(vec3 p, float yaw) {
    const vec4 name = tStation[clampi((int)roundf(47 - p.z / ST_P), ST_LO, ST_HI) - ST_LO];
    MB m = mb();
    m.X = mAt(p, yaw);
    const float L = 2.2f, w = .72f;
    Finish gr = S(0x1f5a3c, M_METAL, .42f);
    vec3 c{0, 0, .95f};
    m.X = m.X * mTrans(c);
    m.st = S(0x0c0d0e, M_PLAIN, .9f);
    m.quad({-L, .008f, w}, {L, .008f, w}, {L, .008f, -w}, {-L, .008f, -w});
    m.st = S(0x9a9488, M_STONE, .8f, 0, .4f);
    for (float z : {-w, w}) m.box({0, .12f, z}, {L + .08f, .12f, .08f}, 4);
    m.box({L, .12f, 0}, {.08f, .12f, w}, 4);
    for (int i = 0; i < 5; i++) {
      m.st = S(rgb(0x8a8a84) * (1 - i * .19f), M_SIDEWALK, .8f);
      m.bbox({-L + i * .3f, .009f, -w}, {-L + i * .3f + .27f, .012f, w}, 4);
    }
    m.st = gr;
    auto rails_ = [&](vec3 a, vec3 b) {
      vec3 d = b - a;
      float l = len(d);
      vec3 u = d / l;
      m.cyl(a + vec3{0, 1.02f, 0}, b + vec3{0, 1.02f, 0}, .035f, .035f, 7);
      m.cyl(a + vec3{0, .34f, 0}, b + vec3{0, .34f, 0}, .018f, .018f, 5, false);
      int n = (int)(l / .15f);
      for (int i = 0; i <= n; i++) {
        vec3 q = a + u * (l * i / n);
        m.box(q + vec3{0, .66f, 0}, {.01f, .34f, .01f}, 12);
      }
      vec3 A = xform(m.X, a + vec3{0, 1.05f, 0}), B = xform(m.X, b + vec3{0, 1.05f, 0});
      rail({A, B}, SF_METAL, "Subway Rail");
      vec3 k = xform(m.X, (a + b) * .5f);
      solid(SOL_BOX, k, {l * .5f, 0, .06f}, atan2f(B.z - A.z, B.x - A.x), 0, p.y + 1.05f, p.y + 1.05f, SF_METAL, true);
    };
    rails_({-L, 0, -w}, {L, 0, -w});
    rails_({-L, 0, w}, {L, 0, w});
    rails_({L, 0, -w}, {L, 0, w});
    rails_({-L, 0, -w}, {-L, 0, w});
    m.st = S(0x8a8e92, M_METAL, .5f, 0, .5f);
    for (int i = 0; i < 9; i++)
      for (float s : {-1.f, 1.f}) {
        float z = -w + (i + .5f) * w * 2 / 9;
        m.cyl({-L, .1f, z - s * .08f}, {-L, 1.0f, z + s * .08f}, .008f, .008f, 4, false);
      }
    vec3 k = xform(m.X, {0, 0, 0});
    solid(SOL_BOX, k, {L, 0, w}, yaw, 0, p.y + 1.02f, p.y + 1.02f, SF_METAL, true);
    for (float z : {-w, w}) {
      m.st = gr;
      m.cyl({-L, 0, z}, {-L, 2.4f, z}, .055f, .045f, 8);
      m.cyl({-L, 2.36f, z}, {-L, 2.42f, z}, .11f, .11f, 10);
      m.st = S(z < 0 ? 0x5cff9a : 0xff5a4a, M_GLOW, .4f, .10f);
      m.ball({-L, 2.58f, z}, {.18f, .18f, .18f}, 12, 8);
    }
    m.st = S(0x141414, M_METAL, .5f);
    m.bbox({-L - .03f, 1.75f, -w}, {-L + .03f, 2.1f, w});
    decal(m, {-L - .035f, 1.77f, -w}, {0, 0, 2 * w}, {0, .3f, 0}, name, .10f);
    decal(m, {-L + .035f, 1.77f, w}, {0, 0, -2 * w}, {0, .3f, 0}, name, .10f);
  }
  // DJ table, two decks and a mixer, speaker stacks at each end. Local +z faces the crowd.
  void djSet(float x, float z, float yaw) {
    float by = ground(x, z, 1).y;
    MB m = mb();
    m.X = mAt({x, by, z}, yaw);
    m.st = S(0x2a2c30, M_METAL, .5f, 0, .3f);
    for (float a : {-1.05f, 1.05f})
      for (float b : {-.3f, .3f}) m.cyl({a, 0, b}, {a, .9f, b}, .022f, .022f, 6, false);
    m.st = S(0x8a6a48, M_PLY, .6f);
    m.box({0, .92f, 0}, {1.15f, .022f, .38f});
    m.st = S(0x14141c, M_CLOTH, .9f);
    patch(m, 30, 2, [](float u, float v) { return vec3{lerp(-1.17f, 1.17f, u), lerp(.02f, .945f, v), .39f + .018f * sinf(u * 60) * (1 - v)}; });
    decal(m, {-1.05f, .30f, .422f}, {2.1f, 0, 0}, {0, .58f, 0}, tDJ, .05f);
    for (float s : {-.62f, .62f}) {
      m.st = S(0x9a9ea2, M_METAL, .35f, 0, .8f);
      m.roundBox({s, .985f, 0}, {.225f, .042f, .175f}, .012f);
      m.st = S(0x2a2a2e, M_METAL, .4f, 0, .5f);
      m.cyl({s - .04f, 1.027f, 0}, {s - .04f, 1.040f, 0}, .152f, .150f, 24);
      m.st = S(0x0c0c0e, M_PLAIN, .22f);
      m.cyl({s - .04f, 1.040f, 0}, {s - .04f, 1.044f, 0}, .148f, .148f, 24);
      m.st = S(s < 0 ? 0xd8301f : 0xf5c518, M_PLAIN, .6f);
      m.cyl({s - .04f, 1.044f, 0}, {s - .04f, 1.046f, 0}, .05f, .05f, 14);
      m.st = S(0xd8dcde, M_METAL, .2f, 0, .9f);
      m.cyl({s + .17f, 1.03f, -.10f}, {s + .17f, 1.09f, -.10f}, .028f, .022f, 8);
      m.cyl({s + .17f, 1.08f, -.10f}, {s + .06f, 1.062f, .06f}, .006f, .005f, 5);
    }
    m.st = S(0x1a1b1f, M_METAL, .4f, 0, .3f);
    m.roundBox({0, .985f, 0}, {.15f, .045f, .175f}, .01f);
    m.st = S(0xe8e8e4, M_PLAIN, .4f);
    for (int i = 0; i < 3; i++) m.box({-.08f + i * .08f, 1.036f, .09f - i * .02f}, {.014f, .010f, .007f});
    for (int i = 0; i < 8; i++) {
      m.st = S(i & 1 ? 0xc8ccd0 : 0xd8301f, M_PLAIN, .4f);
      m.cyl({-.10f + (i % 4) * .066f, 1.03f, -.05f - (i / 4) * .06f}, {-.10f + (i % 4) * .066f, 1.05f, -.05f - (i / 4) * .06f}, .013f, .011f, 7);
    }
    m.st = S(0x60ff90, M_GLOW, .4f, .1f);
    for (int i = 0; i < 5; i++) m.box({.115f, 1.034f, -.02f + i * .02f}, {.008f, .002f, .006f});
    for (float s : {-1.f, 1.f}) {
      float sx = s * 1.68f;
      for (int k = 0; k < 2; k++) {
        float y = .43f + k * .84f;
        m.st = S(0x191a1d, M_PLAIN, .7f);
        m.roundBox({sx, y, 0}, {.33f, .41f, .27f}, .025f);
        auto cone = [&](float cy, float r) {
          m.st = S(0x2c2e33, M_PLAIN, .5f);
          lathe(m, {sx, cy, .268f}, {0, 0, 1},
                {{r * 1.12f, 0}, {r * 1.12f, .012f}, {r, .014f}, {r, .014f}, {r * .9f, .02f}, {r * .35f, -.05f}, {r * .32f, -.03f}, {0, -.012f}}, 20);
        };
        if (k == 0)
          cone(y, .24f);
        else {
          cone(y - .10f, .19f);
          m.st = S(0x0c0c0e, M_PLAIN, .6f);
          m.box({sx, y + .23f, .27f}, {.24f, .085f, .006f});
          m.st = S(0x9a9ea2, M_METAL, .3f, 0, .8f);
          m.box({sx, y + .23f, .277f}, {.03f, .05f, .004f});
        }
        m.st = S(0x8a8e92, M_METAL, .4f, 0, .8f);
        for (float a : {-.31f, .31f})
          for (float b : {-.39f, .39f}) m.box({sx + a, y + b, .262f}, {.03f, .03f, .012f});
      }
      solid(SOL_BOX, xform(m.X, {sx, 0, 0}), {.33f, 0, .27f}, yaw, 0, by + 1.68f, by + 1.68f, SF_WOOD, true);
    }
    crate(m, {-.55f, 0, -.72f}, .1f, 0xc21d1d, 1);
    crate(m, {.35f, 0, -.78f}, -.2f, 0x1f5fae, 1);
    crate(m, {.35f, .285f, -.78f}, -.1f, 0xf2c21a, 1);
    solid(SOL_BOX, {x, 0, z}, {1.17f, 0, .40f}, yaw, 0, by + .95f, by + .95f, SF_WOOD, true);
    wire({xform(m.X, {1.35f, .1f, -.2f}), xform(m.X, {1.1f, .02f, -.5f}), xform(m.X, {2.6f, .02f, -1.0f}), xform(m.X, {5.2f, .02f, -.6f})}, .012f);
    boombox(xform(m.X, {1.68f, 1.68f, 0}), yaw);
  }
  void popTent(float x, float z, float yaw) {  // party canopy
    float by = ground(x, z, .3f).y;
    MB m = mb();
    m.X = mAt({x, by, z}, yaw);
    const float a = 2.2f, b0 = -1.55f, b1 = 1.05f, h = 2.45f;
    m.st = S(0xd4d8da, M_METAL, .4f, 0, .7f);
    for (float s : {-a, a})
      for (float q : {b0, b1}) {
        m.cyl({s, 0, q}, {s, h, q}, .022f, .022f, 6, false);
        m.box({s, .01f, q}, {.06f, .01f, .06f});
        solid(SOL_CYL, xform(m.X, {s, 0, q}), {.04f, 0, .04f}, 0, 0, by + h, by + h, SF_METAL, true);
      }
    vec3 ap{0, h + .72f, (b0 + b1) * .5f}, c[] = {{-a, h, b0}, {a, h, b0}, {a, h, b1}, {-a, h, b1}};
    for (int i = 0; i < 4; i++) {
      m.st = S(i & 1 ? 0xf2efe4 : 0x1f8fb0, M_CLOTH, .9f);
      vec3 p = c[i], q = c[(i + 1) % 4], n = cross(q - p, ap - p);
      if (n.y < 0) n = -n;
      uint32_t k = m.vert(p, n, {0, 0});
      m.vert(q, n, {1, 0});
      m.vert(ap, n, {0, 1});
      m.tri(k, k + 1, k + 2);
      int nf = i & 1 ? 6 : 10;
      for (int j = 0; j < nf; j++) {
        vec3 u = lerp(p, q, (float)j / nf), v = lerp(p, q, (j + 1.f) / nf);
        m.st = S(j & 1 ? 0xf2efe4 : 0xe5186f, M_CLOTH, .9f);
        m.quad(u - vec3{0, .24f, 0}, v - vec3{0, .24f, 0}, v, u);
      }
    }
  }
  void roadSign(float x, float z, float yaw) {
    MB m = mb();
    m.X = mAt({x, 0, z}, yaw);
    m.st = S(0x9aa0a2, M_METAL, .5f, 0, .7f);
    for (float s : {-.4f, .4f}) {
      m.cyl({-.45f, .02f, s}, {.45f, .02f, -s}, .018f, .018f, 6);
    }
    m.cyl({0, .02f, 0}, {0, .75f, 0}, .025f, .025f, 6);
    for (float s : {-1.f, 1.f}) decal(m, {.03f * s, .55f, .52f * s}, {0, 0, -1.04f * s}, {0, 1.04f, 0}, tWork);
    m.st = S(0xf06a14, M_CLOTH);
    for (float q : {-.3f, .3f}) m.box({0, 1.72f, q}, {.004f, .13f, .16f});
    m.st = S(0x9aa0a2, M_METAL, .5f, 0, .7f);
    for (float q : {-.18f, .18f}) m.cyl({0, 1.45f, q * .5f}, {0, 1.86f, q}, .012f, .012f, 5);
    solid(SOL_BOX, {x, 0, z}, {.10f, 0, .45f}, yaw, 0, 1.6f, 1.6f, SF_METAL, true);
  }
  void sidewalkSale(float x, float z, float yaw) {  // folding table of bootleg CDs and sunglasses. Front = local +z
    MB m = mb();
    m.X = mAt({x, CURB, z}, yaw);
    m.st = S(0x3a3c40, M_METAL, .5f, 0, .4f);
    for (float a : {-.8f, .8f}) {
      m.cyl({a, 0, -.28f}, {a, .76f, .28f}, .014f, .014f, 5, false);
      m.cyl({a, 0, .28f}, {a, .76f, -.28f}, .014f, .014f, 5, false);
    }
    m.st = S(0x7a2a5a, M_CLOTH, .9f);
    m.box({0, .775f, 0}, {.95f, .012f, .36f});
    patch(m, 16, 1, [](float u, float v) { return vec3{lerp(-.95f, .95f, u), lerp(.44f, .775f, v), .362f + .015f * sinf(u * 40) * (1 - v)}; });
    decal(m, {-.42f, .46f, .385f}, {.84f, 0, 0}, {0, .29f, 0}, tCD);
    Rng r(5);
    static const unsigned c[] = {0xd8301f, 0xf5c518, 0x1f5fae, 0xf4f0e4, 0x1a7a3c, 0x222228, 0xe5186f};
    for (int i = 0; i < 10; i++)
      for (int j = 0; j < 4; j++) {
        m.st = S(c[r.i(7)], M_PLAIN, .25f);
        mat4 X = m.X;
        m.X = X * mTrans({-.84f + i * .135f, .80f, -.24f + j * .15f}) * mQuat(qaxis({1, 0, 0}, .35f));
        m.box({0, 0, 0}, {.058f, .005f, .062f});
        m.X = X;
      }
    for (int i = 0; i < 5; i++)
      for (int j = 0; j < 3; j++) {
        vec3 p{.56f + j * .13f, .80f, -.24f + i * .11f};
        m.st = S(0x0c0c10, M_CARPAINT, .3f);
        for (float s : {-.026f, .026f}) m.cyl(p + vec3{s, 0, 0}, p + vec3{s, .006f, .008f}, .023f, .023f, 8);
      }
    solid(SOL_BOX, {x, 0, z}, {.96f, 0, .37f}, yaw, 0, CURB + .79f, CURB + .79f, SF_WOOD, true);
  }
  void couch(float x, float z, float yaw) {  // free to a good home; seat front edge grinds
    float by = ground(x, z, 1).y;
    MB m = mb();
    m.X = mAt({x, by, z}, yaw);
    Finish f = S(0x8a5a3a, M_CLOTH, .95f), d = S(0x6a4028, M_CLOTH, .95f);
    m.st = d;
    m.roundBox({0, .22f, 0}, {.98f, .16f, .40f}, .04f);
    m.st = f;
    for (float s : {-.46f, .46f}) {
      m.roundBox({s, .44f, -.05f}, {.45f, .09f, .36f}, .05f);
      m.roundBox({s, .68f, .30f}, {.45f, .24f, .10f}, .06f);
    }
    for (float s : {-1.f, 1.f}) m.roundBox({s * 1.02f, .38f, 0}, {.12f, .28f, .42f}, .06f);
    m.st = d;
    m.roundBox({0, .52f, .42f}, {1.02f, .36f, .05f}, .03f);
    m.st = S(0x2a1c12, M_WOOD);
    for (float a : {-.9f, .9f})
      for (float b : {-.33f, .33f}) m.box({a, .03f, b}, {.03f, .04f, .03f});
    decal(m, {.30f, .56f, .175f}, {-.52f, 0, 0}, {0, .40f, .02f}, tHydro);
    vec3 fw = yawDir(yaw), rt{-fw.z, 0, fw.x}, c{x, 0, z};
    solid(SOL_BOX, c - rt * .06f, {.92f, 0, .36f}, yaw, 0, by + .52f, by + .52f, SF_WOOD, true);
    solid(SOL_BOX, c + rt * .38f, {1.1f, 0, .11f}, yaw, 0, by + .89f, by + .89f, SF_WOOD, true);
    for (float s : {-1.02f, 1.02f}) solid(SOL_BOX, c + fw * s, {.12f, 0, .42f}, yaw, 0, by + .66f, by + .66f, SF_WOOD, true);
  }
  void aFrame(float x, float z, float yaw, vec4 uv) {
    MB m = mb();
    m.X = mAt({x, CURB, z}, yaw);
    for (float s : {-1.f, 1.f}) {
      m.st = S(0x5a3c22, M_WOOD, .7f);
      vec3 a{s * .26f, .02f, -.32f * s}, r{0, 0, .64f * s}, u{-s * .22f, .92f, 0};
      m.quad(a, a + r, a + r + u, a + u);
      decal(m, a + r + vec3{s * .006f, .05f, -.03f * s}, {0, 0, -.58f * s}, u * .9f, uv);
    }
    solid(SOL_BOX, {x, 0, z}, {.26f, 0, .32f}, yaw, 0, CURB + .94f, CURB + .94f, SF_WOOD, true);
  }
  void fruitStand(float x, float z, float w) {  // tiered produce boxes against the deli front (north side, faces +z)
    MB m = mb();
    m.X = mAt({x, CURB, z});
    m.st = S(0x1a7a3c, M_WOOD, .7f);
    for (int j = 0; j < 3; j++) m.box({0, .22f + j * .17f, -.30f - j * .24f}, {w * .5f, .22f + j * .17f, .13f});
    Rng r(6);
    static const unsigned fc[] = {0xe8861c, 0xc21d1d, 0x7ab040, 0xf2c230, 0x6a2a4a, 0xf0a08a, 0x3f7a2a};
    int n = (int)(w / .44f);
    for (int j = 0; j < 3; j++)
      for (int i = 0; i < n; i++) {
        float cx = -w * .5f + (i + .5f) * w / n, y = .44f + j * .34f, zz = -.30f - j * .24f;
        m.st = S(0xb8905c, M_WOOD, .8f);
        for (float s : {-1.f, 1.f}) {
          m.box({cx, y + .05f, zz + s * .115f}, {w / n * .47f, .05f, .008f});
          m.box({cx + s * w / n * .46f, y + .05f, zz}, {.008f, .05f, .115f});
        }
        vec3 c = rgb(fc[(i * 3 + j * 2) % 7]);
        for (int k = 0; k < 10; k++) {
          m.st = S(c * r.r(.82f, 1.12f), M_PLAIN, .45f);
          m.ball({cx + ((k % 5) - 2) * .078f, y + .07f + r.r(0, .035f), zz + (k / 5 ? .05f : -.05f)}, {.046f, .044f, .046f}, 7, 4);
        }
      }
    decal(m, {-w * .3f, .12f, -.165f}, {w * .6f, 0, 0}, {0, .24f, 0}, tFresh);
    solidBox({x - w * .5f, 0, z - .9f}, {x + w * .5f, CURB + .55f, z - .16f}, SF_WOOD, true);
  }
  void gumball(float x, float z, unsigned c) {
    MB m = mb();
    m.X = mAt({x, CURB, z});
    m.st = S(0x2a2c30, M_METAL, .5f, 0, .4f);
    m.cyl({0, 0, 0}, {0, .04f, 0}, .15f, .13f, 12);
    m.cyl({0, .04f, 0}, {0, .72f, 0}, .025f, .025f, 7, false);
    m.st = S(c, M_CARPAINT, .3f);
    m.roundBox({0, .82f, 0}, {.10f, .11f, .10f}, .02f);
    m.cyl({0, 1.20f, 0}, {0, 1.26f, 0}, .10f, .06f, 14);
    Rng r((int)(x * 9));
    static const unsigned g[] = {0xd8301f, 0xf5c518, 0x1f5fae, 0xf4f0e4, 0x3fae5a, 0xe5186f};
    for (int i = 0; i < 34; i++) {
      m.st = S(g[r.i(6)], M_CARPAINT, .3f);
      vec3 d = r.dir();
      m.ball(vec3{0, 1.05f, 0} + vec3{d.x * .115f, d.y * .11f, d.z * .115f}, {.03f, .03f, .03f}, 6, 4);
    }
    MB gl(&glass);
    gl.X = m.X;
    gl.st = S(0xb0c4c4, M_PANE, .05f);
    gl.ball({0, 1.06f, 0}, {.155f, .15f, .155f}, 14, 9);
    m.st = S(0xc8ccd0, M_METAL, .3f, 0, .9f);
    m.cyl({0, .82f, .10f}, {0, .82f, .125f}, .035f, .035f, 10);
    solid(SOL_CYL, {x, 0, z}, {.13f, 0, .13f}, 0, 0, CURB + 1.26f, CURB + 1.26f, SF_METAL, true);
  }
  void polePennant(float x, float z, float y, float side, int k) {  // festival banner on a lamp post, facing up and down the street
    MB m = mb();
    m.st = S(0x24302c, M_METAL, .5f, 0, .2f);
    for (float q : {y, y + 1.62f}) m.cyl({x, q, z}, {x, q, z + side * .78f}, .018f, .018f, 6);
    for (float s : {-1.f, 1.f}) {
      float a = side > 0 ? .12f : -.72f;
      decal(m, {x + s * .012f, y + .02f, z + (s > 0 ? a + .60f : a)}, {0, 0, s > 0 ? -.60f : .60f}, {0, 1.58f, 0}, tPole[k & 1], 0, {.78f, .78f, .78f});
    }
  }
  // Clothes line: shirts, trousers and a sheet pegged along a sagging cord.
  void laundry(vec3 a, vec3 b, int seed) {
    Rng r(seed);
    auto p = sag(a, b, .35f, 24);
    wire(p, .008f, 0xd8d4c8);
    MB m = mb();
    vec3 d = norm(flat(b - a)), n = norm(cross(d, vec3{0, 1, 0}));
    static const unsigned c[] = {0xe8e4d8, 0x3a5a9a, 0xb83a3a, 0xe0b84a, 0x5a8a6a, 0xe5a0b0, 0x2c2e36, 0x6ab0d0};
    float s = 1, L = len(b - a);
    while (s < L - 1.4f) {
      int k = r.i(3);
      float w = k == 0 ? 1.1f : .62f, h = k == 0 ? 1.0f : k == 1 ? .72f : .95f;
      float t0 = s / L, t1 = (s + w) / L;
      auto top = [&](float u) {
        float t = lerp(t0, t1, u);
        return lerp(a, b, t) - vec3{0, .35f * 4 * t * (1 - t), 0};
      };
      m.st = S(c[r.i(8)], M_CLOTH, .9f);
      float ph = r.r(0, 6), sw = r.r(.04f, .16f);
      auto piece = [&](float u0, float u1, float v0, float v1) {
        patch(m, 4, 3, [&](float u, float v) {
          float U = lerp(u0, u1, u), V = lerp(v0, v1, v);
          return top(U) - vec3{0, V * h, 0} + n * (V * (sw + .05f * sinf(U * 7 + ph)));
        });
      };
      if (k == 0)
        piece(0, 1, 0, 1);
      else if (k == 1) {
        piece(.2f, .8f, 0, 1);
        piece(0, .2f, .02f, .42f);
        piece(.8f, 1, .02f, .42f);
      } else {
        piece(.15f, .85f, 0, .32f);
        piece(.15f, .47f, .32f, 1);
        piece(.53f, .85f, .32f, 1);
      }
      s += w + r.r(.15f, .5f);
    }
  }
  // Flat artwork on the pavement.
  void groundArt(vec3 c, vec3 r, vec3 u, vec4 uv, float y = .006f) {
    sign({c.x - (r.x + u.x) * .5f, c.y + y, c.z - (r.z + u.z) * .5f}, r, u, uv, 0, {.92f, .92f, .92f});
  }

  // ---- vehicles ----  Parked and moving ones share these meshes. Local +x is the nose; origin on the ground.
  struct CarSpec {
    std::vector<vec2> top, wid;
    float y0, wf, wr, r, ra, belt, zb, roof, zr, a0, a1, c0, c1, bulge, crown;
  };  // top/wid: hood-roofline height and half width along x; a/c: windscreen and rear glass x at belt and roof
  static const CarSpec &carSpec(int kind) {
    static const CarSpec sedan{
        {{-2.64f, .80f}, {-2.60f, .90f}, {-2.45f, .965f}, {-1.7f, .985f}, {0, .97f}, {1.0f, .965f}, {1.9f, .905f}, {2.35f, .85f}, {2.55f, .79f}, {2.64f, .70f}},
        {{-2.64f, .86f}, {-2.5f, .92f}, {-1.8f, .965f}, {0, .975f}, {1.4f, .965f}, {2.2f, .93f}, {2.5f, .88f}, {2.64f, .80f}},
        .24f,
        1.56f,
        -1.42f,
        .33f,
        .41f,
        .95f,
        .81f,
        1.395f,
        .61f,
        1.02f,
        .27f,
        -1.66f,
        -1.02f,
        .30f,
        .045f};
    static const CarSpec van{{{-2.66f, 1.08f}, {-2.62f, 1.15f}, {1.72f, 1.16f}, {2.05f, 1.12f}, {2.42f, 1.05f}, {2.58f, .97f}, {2.66f, .84f}},
                             {{-2.66f, .95f}, {-2.5f, .985f}, {1.6f, .985f}, {2.2f, .96f}, {2.5f, .90f}, {2.66f, .82f}},
                             .30f,
                             1.78f,
                             -1.55f,
                             .36f,
                             .43f,
                             1.13f,
                             .95f,
                             2.02f,
                             .85f,
                             1.80f,
                             1.02f,
                             -2.63f,
                             -2.55f,
                             .12f,
                             .07f};
    static const CarSpec truck{{{.92f, 1.22f}, {2.6f, 1.22f}, {2.84f, 1.17f}, {2.95f, 1.05f}, {3.0f, .86f}},
                               {{.92f, .98f}, {2.3f, .98f}, {2.75f, .95f}, {2.95f, .90f}, {3.0f, .84f}},
                               .42f,
                               2.05f,
                               -2.05f,
                               .41f,
                               .48f,
                               1.20f,
                               .95f,
                               2.12f,
                               .86f,
                               2.78f,
                               2.36f,
                               .94f,
                               1.0f,
                               .10f,
                               .06f};
    return kind <= 2 ? sedan : kind == 3 ? van : truck;
  }
  // pane receives see-through glass; without it (moving traffic) the windows are opaque mirrors. tint overrides the paint.
  void car(MB &m, int kind, MB *pane = nullptr, unsigned tint = 0) {  // 0 cab, 1 sedan, 2 police, 3 van, 4 box truck
    static const unsigned cols[] = {0xf0b010, 0x7a1f24, 0xe8eaec, 0x35567c, 0x2f6a9a};
    const CarSpec &s = carSpec(kind);
    bool sd = kind <= 2, tk = kind == 4;
    vec3 c = rgb(tint ? tint : cols[kind]);
    float x0 = s.top[0].x, x1 = s.top.back().x;
    Finish paint = S(c, M_CARPAINT, .32f), trim = S(0x17191b, M_PLAIN, .5f), chrome = S(0xc9ccd0, M_METAL, .22f, 0, .9f);
    auto topY = [&](float x) { return tab(s.top, x); };
    auto sideZ = [&](float x, float y) {
      float d = y - .56f;
      return tab(s.wid, x) - (d > 0 ? s.bulge : .8f) * d * d;
    };
    auto sill = [&](float x) {
      float y = s.y0;
      for (float w : {s.wf, s.wr}) {
        float d = fabsf(x - w);
        if (d < s.ra) y = std::max(y, s.r + sqrtf(s.ra * s.ra - d * d));
      }
      return y;
    };
    // lower body: one skin from sill to hood centre line, with the arches cut into its lower edge
    std::vector<float> xs;
    for (float x = x0; x < x1; x += .42f) xs.push_back(x);
    for (auto &p : s.top) xs.push_back(p.x);
    for (float w : {s.wf, s.wr})
      if (w > x0)
        for (int i = 0; i <= 10; i++) {
          float q = w - cosf(PI * i / 10) * s.ra * .9995f;
          xs.push_back(q);
          if (i % 10 == 0) xs.push_back(q + (i ? .006f : -.006f));
        }
    std::sort(xs.begin(), xs.end());
    xs.erase(std::unique(xs.begin(), xs.end(), [](float a, float b) { return b - a < .004f; }), xs.end());
    int nx = (int)xs.size();
    const int K = 10;
    auto skin = [&](float x, int k) {
      float yt = topY(x), ys = yt - .055f, yl = std::min(sill(x), ys - .01f);
      if (k <= 5) {
        static const float t[] = {0, .22f, .46f, .70f, .88f, 1};
        float y = lerp(yl, ys, t[k]);
        return vec3{x, y, sideZ(x, y)};
      }
      static const float zf[] = {.965f, .90f, .62f, .3f, 0}, yf[] = {.48f, .72f, .93f, .99f, 1};
      return vec3{x, lerp(ys, yt, yf[k - 6]), sideZ(x, ys) * zf[k - 6]};
    };
    m.st = paint;
    for (float q : {-1.f, 1.f}) {
      uint32_t b = (uint32_t)m.out->v.size();
      for (int i = 0; i < nx; i++)
        for (int k = 0; k <= K; k++) {
          vec3 p = skin(xs[i], k), du = skin(xs[std::min(i + 1, nx - 1)], std::max(k, 1)) - skin(xs[std::max(i - 1, 0)], std::max(k, 1)),
               hi = k < K ? skin(xs[i], k + 1) : skin(xs[i], K - 1) * vec3{1, 1, -1}, dv = hi - skin(xs[i], std::max(k - 1, 0));
          vec3 n = cross(du, dv);
          if (n.y * .3f + n.z < 0 && k < 6) n = -n;
          if (k >= 6 && n.y < 0) n = -n;
          p.z *= q;
          n.z *= q;
          m.vert(p, n, {p.x, p.y});
        }
      for (int i = 0; i + 1 < nx; i++)
        for (int k = 0; k < K; k++) {
          uint32_t a = b + i * (K + 1) + k;
          m.tri(a, a + K + 1, a + K + 2);
          m.tri(a, a + K + 2, a + 1);
        }
      for (int e = 0; e < 2; e++) {
        float x = e ? x1 : x0;
        uint32_t o = m.vert({x, .6f, 0}, {e ? 1.f : -1.f, 0, 0}, {0, 0});
        for (int k = 0; k <= K; k++) {
          vec3 p = skin(x, k);
          p.z *= q;
          m.vert(p, {e ? 1.f : -1.f, 0, 0}, {p.z, p.y});
        }
        for (int k = 0; k < K; k++) m.tri(o, o + k + 1, o + k + 2);
        m.tri(o, o + 1, m.vert({x, s.y0, 0}, {e ? 1.f : -1.f, 0, 0}, {0, 0}));
      }
    }
    // wheels in their wells
    auto wheel = [&](float x, bool dual) {
      for (float q : {-1.f, 1.f}) {
        float zo = std::min(sideZ(std::max(x, x0), .5f), .97f) - .035f;
        if (dual) zo = 1.04f;
        vec3 o{x, s.r, q * (zo - .20f)}, d{0, 0, q};
        if (!dual) {
          m.st = S(0x08090a, M_PLAIN, .9f);
          patch(m, 8, 1, [&](float u, float v) { return vec3{x - cosf(u * PI) * s.ra, s.r + sinf(u * PI) * s.ra, q * lerp(zo - .42f, zo + .01f, v)}; });
          m.box({x, .5f, q * (zo - .43f)}, {s.ra, .22f, .005f});
          m.st = paint;
          patch(m, 10, 2, [&](float u, float v) {
            float a = u * PI, r = s.ra - .012f + v * .045f;
            vec3 p{x - cosf(a) * r, s.r + sinf(a) * r, 0};
            p.z = q * (sideZ(p.x, p.y) + (v > .1f && v < .9f ? .014f : -.004f));
            return p;
          });
        }
        float R0 = s.r;
        m.st = S(0x141416, M_RUBBER, .85f);
        lathe(m, o, d,
              {{R0 * .62f, -.02f},
               {R0 * .93f, -.02f},
               {R0, .03f},
               {R0, .17f},
               {R0 * .95f, .205f},
               {R0 * .70f, .215f},
               {R0 * .64f, .20f},
               {R0 * .64f, .20f},
               {R0 * .63f, .165f}},
              20);
        m.st = S(kind == 0 || !sd ? 0x8f959a : 0xb4b9bd, M_METAL, .28f, 0, .85f);
        lathe(m, o, d, {{R0 * .645f, .195f}, {R0 * .60f, .205f}, {R0 * .52f, .16f}, {R0 * .40f, .175f}, {R0 * .24f, .20f}, {R0 * .22f, .22f}, {0, .23f}}, 16);
        m.st = S(0x202326, M_PLAIN, .8f);
        for (int i = 0; i < 8; i++) {
          float a = TAU * i / 8;
          vec3 p = o + vec3{cosf(a) * R0 * .50f, sinf(a) * R0 * .50f, q * .172f};
          m.box(p, {.018f, .018f, .006f});
        }
      }
    };
    wheel(s.wf, false);
    wheel(s.wr, tk);
    m.st = S(0x0c0d0e, M_PLAIN, .9f);
    m.box({(std::max(x0, -2.5f) + 2.4f) * .5f, .34f, 0}, {(2.4f - std::max(x0, -2.5f)) * .5f, .07f, .55f});
    // greenhouse: every pillar and window lies in one leaning side plane, so nothing stands proud
    auto P = [&](vec2 l, float v, float q, float in = 0) { return vec3{lerp(l.x, l.y, v), lerp(s.belt, s.roof, v), q * (lerp(s.zb, s.zr, v) - in)}; };
    MB &g = pane ? *pane : m;
    Finish gf = pane ? S(0x51625e, M_PANE, .08f, 0, .16f) : S(0x36444c, M_METAL, .10f, 0, .82f);
    auto strip = [&](MB &t, vec2 a, vec2 b, float v0, float v1, float in = 0) {
      for (float q : {-1.f, 1.f}) t.quad(P(a, v0, q, in), P(b, v0, q, in), P(b, v1, q, in), P(a, v1, q, in));
    };
    vec2 A{s.a0, s.a1}, A2{s.a0 - .10f, s.a1 - .06f}, C{s.c0, s.c1}, B0, B1, C0;
    if (sd) {
      B0 = {-.20f, -.21f};
      B1 = {-.30f, -.30f};
      C0 = {-1.12f, -.84f};
    } else {
      B0 = {s.a0 - 1.0f, s.a1 - .55f};
      B1 = C0 = C;
      if (tk) B0 = {1.22f, 1.22f};
    }
    const float v0 = -.07f, hd = sd ? .93f : .84f;
    m.st = paint;
    strip(m, A, A2, v0, 1);
    strip(m, A2, C, hd, 1);
    if (sd) strip(m, B0, B1, v0, hd);
    strip(m, C0, C, v0, hd);
    if (!sd) strip(m, B0, C, v0, hd);
    g.st = gf;
    strip(g, A2, B0, 0, hd, .012f);
    if (sd) strip(g, B1, C0, 0, hd, .012f);
    m.st = trim;
    strip(m, A2, sd ? C0 : B0, v0, .035f, -.004f);
    if (sd)
      for (vec2 b : {B0, B1}) strip(m, b, b + vec2{.012f, .012f}, .03f, hd, -.003f);
    auto screen = [&](float xa, float xb, float bow, float v, float u) {
      float z = lerp(s.zb, s.zr, v) * (u * 2 - 1);
      return vec3{lerp(xa, xb, v) + bow * (1 - (u * 2 - 1) * (u * 2 - 1)) * (1 - v * .4f), lerp(s.belt, s.roof, v), z};
    };
    for (int e = 0; e < 2; e++) {
      float a = e ? s.c0 : s.a0, b = e ? s.c1 : s.a1, bow = e ? (sd ? -.10f : -.03f) : .11f;
      bool solidRear = e && !sd;
      auto f = [&](float u, float v) { return screen(a, b, bow, lerp(-.08f, 1, v), u); };
      if (solidRear) {
        m.st = paint;
        patch(m, 6, 3, f);
        g.st = gf;
        if (!tk)
          for (float q : {-1.f, 1.f}) {
            m.st = trim;
            m.box({s.c0 - .02f, 1.62f, q * .42f}, {.02f, .24f, .30f});
            m.st = gf;
            if (!pane)
              m.box({s.c0 - .045f, 1.62f, q * .42f}, {.004f, .21f, .27f});
            else {
              m.st = S(0x1a2226, M_METAL, .1f, 0, .5f);
              m.box({s.c0 - .045f, 1.62f, q * .42f}, {.004f, .21f, .27f});
            }
          }
        continue;
      }
      g.st = gf;
      patch(g, 8, 2, f);
      m.st = trim;
      for (float q : {0.f, 1.f})
        patch(m, 1, 2, [&](float u, float v) {
          vec3 p = f(q ? 1 - u * .035f : u * .035f, v);
          p.x += e ? -.006f : .006f;
          return p;
        });
      patch(m, 8, 1, [&](float u, float v) {
        vec3 p = f(u, v * .10f);
        p.x += e ? -.006f : .006f;
        return p;
      });
    }
    m.st = paint;
    patch(m, 8, 6, [&](float u, float v) {
      float z = u * 2 - 1, x = v * 2 - 1, xa = s.c1 - .02f, xb = s.a1 + .02f, bow = .07f * (1 - z * z);
      return vec3{lerp(xa - (sd ? bow : 0), xb + bow, v), s.roof - .012f + s.crown * (1 - z * z * z * z) * (1 - .5f * x * x * x * x), z * (s.zr + .012f)};
    });
    // cabin fittings, seen through the glass
    {
      float f0 = s.belt - .02f, sx = sd ? -.12f : tk ? 1.42f : .72f, dx = s.a0 - .22f;
      m.st = S(0x15161a, M_PLAIN, .9f);
      m.box({(s.a0 + (sd ? s.c0 : B0.x - .1f)) * .5f, f0 + .035f, 0}, {(s.a0 - (sd ? s.c0 : B0.x - .1f)) * .5f - .02f, .012f, s.zb - .04f});
      Finish seat = S(kind == 0 ? 0x23252a : kind == 2 ? 0x1c2230 : 0x5a4a3c, M_CLOTH, .8f);
      m.st = seat;
      for (float q : {-.38f, .38f}) {
        m.roundBox({sx, f0 + .13f, q}, {.07f, .17f, .25f}, .05f);
        m.roundBox({sx - .02f, f0 + .34f, q}, {.045f, .06f, .12f}, .035f);
      }
      if (sd) {
        m.roundBox({-1.05f, f0 + .10f, 0}, {.09f, .15f, .60f}, .05f);
        m.st = S(0x2a2c30, M_PLAIN, .8f);
        m.box({-1.38f, f0 + .05f, 0}, {.22f, .01f, .62f});
      }
      m.st = S(0x1c1d21, M_PLAIN, .8f);
      m.roundBox({dx, f0 + .05f, 0}, {.16f, .06f, s.zb - .08f}, .04f);
      mat4 X = m.X;
      m.X = X * mTrans({dx - .24f, f0 + .10f, -.38f}) * mQuat(qaxis({0, 0, 1}, -.45f));
      for (int i = 0; i < 12; i++) {
        float a = TAU * i / 12, b = TAU * (i + 1) / 12;
        m.cyl({0, cosf(a) * .17f, sinf(a) * .17f}, {0, cosf(b) * .17f, sinf(b) * .17f}, .013f, .013f, 5, false);
      }
      m.box({0, 0, 0}, {.01f, .02f, .16f});
      m.X = X;
      m.box({s.a1 + .05f, s.roof - .10f, 0}, {.012f, .035f, .11f});
      if (kind == 0) {
        m.st = S(0x30343a, M_METAL, .5f);
        m.box({-.26f, f0 + .23f, 0}, {.008f, .22f, .62f});
      }
    }
    // panel gaps, handles, mirrors, rub strips
    auto gap = [&](float x, float ya, float yb) {
      m.st = S(0x0a0a0b, M_PLAIN, .8f);
      for (float q : {-1.f, 1.f})
        for (int i = 0; i < 4; i++) {
          float a = lerp(ya, yb, i / 4.f), b = lerp(ya, yb, (i + 1) / 4.f);
          m.quad({x - .006f, a, q * (sideZ(x, a) + .002f)}, {x + .006f, a, q * (sideZ(x, a) + .002f)}, {x + .006f, b, q * (sideZ(x, b) + .002f)},
                 {x - .006f, b, q * (sideZ(x, b) + .002f)});
        }
    };
    auto onSide = [&](float xa, float xb, float y, float h, float t) {
      for (float q : {-1.f, 1.f}) {
        float a = sideZ(xa, y), b = sideZ(xb, y);
        m.box({(xa + xb) * .5f, y, q * ((a + b) * .5f)}, {(xb - xa) * .5f, h, t});
      }
    };
    if (sd) {
      for (float x : {.86f, -.25f}) gap(x, .28f, .92f);
      gap(-1.02f, .73f, .92f);
      m.st = chrome;
      for (float x : {-.14f, -.88f}) onSide(x, x + .15f, .82f, .014f, .012f);
      m.st = trim;
      onSide(s.wr + .43f, s.wf - .43f, .545f, .026f, .012f);
    } else {
      gap(s.a0 - .12f, .45f, 1.1f);
      gap(B0.x + .02f, tk ? .5f : .45f, 1.1f);
      m.st = trim;
      onSide(B0.x + .08f, B0.x + .24f, .98f, .018f, .014f);
      if (!tk) {
        gap(-.72f, .45f, 1.1f);
        m.st = trim;
        onSide(-2.5f, B0.x - .1f, 1.10f, .010f, .008f);
      }
    }
    for (float q : {-1.f, 1.f}) {
      m.st = sd ? paint : trim;
      float mx = s.a0 - (sd ? .22f : .10f), my = s.belt + (sd ? .07f : .22f), mz = s.zb + (sd ? .15f : .17f);
      m.roundBox({mx, my, q * mz}, {.05f, sd ? .055f : .13f, sd ? .10f : .08f}, .025f);
      m.st = trim;
      m.box({mx, my - (sd ? .05f : .10f), q * (mz - .10f)}, {.022f, .016f, .08f});
      m.st = chrome;
      m.box({mx - .052f, my, q * mz}, {.002f, sd ? .042f : .11f, sd ? .082f : .065f});
    }
    // nose and tail
    float nx1 = x1, ly = sd ? .665f : tk ? .72f : .80f, gy = sd ? .665f : tk ? .98f : .80f, by = sd ? .43f : tk ? .56f : .46f;
    m.st = sd ? paint : S(0x2a2c2f, M_PLAIN, .6f);
    m.roundBox({nx1 - .02f, by, 0}, {.12f, .12f, tab(s.wid, x1) + .10f}, .05f);
    m.st = trim;
    m.box({nx1 + .102f, by + .015f, 0}, {.006f, .025f, tab(s.wid, x1) + .02f});
    m.st = S(0x0d0e10, M_PLAIN, .7f);
    m.box({nx1 + .004f, gy, 0}, {.018f, .078f, .40f});
    m.st = chrome;
    for (float q : {-1.f, 1.f}) {
      m.box({nx1 + .01f, gy + q * .082f, 0}, {.026f, .010f, .42f});
      m.box({nx1 + .01f, gy, q * .41f}, {.026f, .088f, .012f});
    }
    for (int i = -4; i <= 4; i++) m.box({nx1 + .018f, gy, i * .085f}, {.012f, .075f, .007f});
    for (float q : {-1.f, 1.f}) {
      m.st = S(0xdfe6ea, M_METAL, .10f, 0, .75f);
      m.roundBox({nx1 - .055f, ly, q * .60f}, {.075f, .080f, .165f}, .03f);
      m.st = S(0xfff6e0, M_GLOW, .2f, 0);
      m.cyl({nx1 + .015f, ly, q * .60f}, {nx1 + .023f, ly, q * .60f}, .058f, .058f, 12);
      m.st = S(0xe07a18, M_CARPAINT, .25f);
      m.roundBox({nx1 - .13f, ly, q * (tab(s.wid, nx1 - .12f) - .055f)}, {.075f, .072f, .058f}, .025f);
    }
    if (!tk) {
      m.st = sd ? paint : S(0x2a2c2f, M_PLAIN, .6f);
      m.roundBox({x0 + .02f, sd ? .47f : .44f, 0}, {.12f, sd ? .125f : .09f, tab(s.wid, x0) + .07f}, .05f);
      m.st = trim;
      m.box({x0 - .102f, sd ? .49f : .46f, 0}, {.006f, .025f, .84f});
      for (float q : {-1.f, 1.f}) {
        m.st = S(0xa81418, M_CARPAINT, .25f);
        if (sd) {
          m.roundBox({x0 + .035f, .725f, q * .63f}, {.055f, .075f, .21f}, .025f);
          m.st = S(0xe8e4dc, M_CARPAINT, .3f);
          m.box({x0 - .022f, .69f, q * .52f}, {.004f, .025f, .06f});
          m.st = S(0xd86a18, M_CARPAINT, .3f);
          m.box({x0 - .022f, .69f, q * .74f}, {.004f, .025f, .07f});
        } else {
          m.roundBox({x0 + .01f, 1.02f, q * .86f}, {.045f, .17f, .07f}, .02f);
          m.st = S(0x9a9da0, M_METAL, .5f, 0, .5f);
          m.box({x0 - .01f, 1.05f, q * .06f}, {.03f, .10f, .02f});
        }
      }
      gapRear(m, x0, sd);
    }
    if (sd) {
      decal(m, {x0 - .012f, .635f, -.17f}, {0, 0, .34f}, {0, .17f, 0}, tPlate);
      m.st = trim;
      m.cyl({1.3f, topY(1.3f) - .01f, .78f}, {1.18f, topY(1.3f) + .62f, .78f}, .004f, .003f, 4, false);
      m.box({1.06f, .975f, 0}, {.05f, .006f, .68f});
      m.st = S(0x55585c, M_METAL, .5f, 0, .7f);
      m.cyl({x0 - .06f, .27f, -.5f}, {x0 + .3f, .27f, -.5f}, .035f, .035f, 8);
    } else if (!tk)
      decal(m, {x0 - .115f, .40f, -.17f}, {0, 0, .34f}, {0, .17f, 0}, tPlate);
    if (kind == 0) {
      m.st = trim;
      m.box({-.40f, s.roof + s.crown + .005f, 0}, {.12f, .012f, .34f});
      m.st = S(0xfbe9a0, M_GLOW, .4f, .015f);
      m.roundBox({-.40f, s.roof + s.crown + .10f, 0}, {.085f, .085f, .31f}, .03f);
      float rx = .087f;
      decal(m, {-.40f + rx, s.roof + s.crown + .025f, .29f}, {0, 0, -.58f}, {0, .15f, 0}, tTaxi, .06f);
      decal(m, {-.40f - rx, s.roof + s.crown + .025f, -.29f}, {0, 0, .58f}, {0, .15f, 0}, tTaxi, .06f);
      for (float q : {-1.f, 1.f}) {
        float z = q * (sideZ(.3f, .72f) + .012f);
        decal(m, {.40f - .37f * q, .61f, z}, {.74f * q, 0, 0}, {0, .23f, 0}, tCabDoor);
      }
    }
    if (kind == 2) {
      m.st = trim;
      m.box({-.35f, s.roof + s.crown + .012f, 0}, {.10f, .02f, .55f});
      for (float q : {-1.f, 1.f}) {
        m.st = S(q < 0 ? 0xc81a1a : 0x1a3ad0, M_GLOW, .3f, .05f);
        m.roundBox({-.35f, s.roof + s.crown + .085f, q * .30f}, {.12f, .058f, .27f}, .03f);
        m.st = S({1, 1, 1}, M_SIGN, .6f);
        patch(
            m, 12, 4,
            [&](float u, float v) {
              float x = .30f + q * (u - .5f) * 2.1f, y = .60f + .30f * v;
              return vec3{x, y, q * (sideZ(x, y) + .006f)};
            },
            tPoliceDoor);
        m.st = S(0x1c4494, M_CARPAINT, .3f);
        for (vec2 e : {vec2{-2.35f, -1.9f}, vec2{1.42f, 2.2f}})
          for (int i = 0; i < 4; i++) {
            float a = lerp(e.x, e.y, i / 4.f), b = lerp(e.x, e.y, (i + 1) / 4.f);
            m.quad({a, .80f, q * (sideZ(a, .80f) + .003f)}, {b, .80f, q * (sideZ(b, .80f) + .003f)}, {b, .85f, q * (sideZ(b, .85f) + .003f)},
                   {a, .85f, q * (sideZ(a, .85f) + .003f)});
          }
      }
      m.st = S(0xa0a4a8, M_METAL, .3f, 0, .9f);
      m.cyl({1.02f, 1.06f, -.70f}, {1.10f, 1.06f, -.70f}, .05f, .06f, 10);
    }
    if (kind == 3) {
      for (float q : {-1.f, 1.f}) {
        auto sp = [&](float x, float y) {
          float v = (y - s.belt) / (s.roof - s.belt);
          return vec3{x, y, q * (lerp(s.zb, s.zr, v) + .006f)};
        };
        vec3 a = sp(q > 0 ? -2.35f : .55f, 1.18f), b = sp(q > 0 ? -2.35f : .55f, 1.84f);
        decal(m, a, {2.9f * q, 0, 0}, b - a, tVan);
      }
      m.st = S(0x9a9da0, M_METAL, .4f, 0, .8f);
      for (float x : {-2.2f, -1.0f, .3f}) {
        m.cyl({x, 2.14f, -.72f}, {x, 2.14f, .72f}, .018f, .018f, 6);
        for (float q : {-.72f, .72f}) m.cyl({x, 2.03f, q}, {x, 2.14f, q}, .014f, .014f, 5, false);
      }
      for (float q : {-.25f, .15f}) m.cyl({-2.5f, 2.18f, q}, {.6f, 2.18f, q}, .022f, .022f, 6);
      for (int i = 0; i < 9; i++) m.cyl({-2.35f + i * .34f, 2.18f, -.25f}, {-2.35f + i * .34f, 2.18f, .15f}, .014f, .014f, 5, false);
    }
    if (tk) truckBody(m);
  }
  static void gapRear(MB &m, float x0, bool sd) {
    m.st = S(0x0a0a0b, M_PLAIN, .8f);
    if (sd) {
      m.box({x0 - .001f, .615f, 0}, {.004f, .006f, .70f});
    } else {
      m.box({x0 - .002f, .85f, 0}, {.004f, .30f, .006f});
      m.box({x0 + .025f, 1.6f, 0}, {.012f, .44f, .007f});
    }
  }
  void truckBody(MB &m) {  // cargo box, roll door, rails, step bumper and lamps
    const float a = -3.62f, b = .80f, lo = .92f, hi = 3.12f, w = 1.10f;
    m.st = S(0xe6e3da, M_PLAIN, .5f);
    m.box({(a + b) * .5f, (lo + hi) * .5f, 0}, {(b - a) * .5f, (hi - lo) * .5f, w});
    m.st = S(0xa9adb0, M_METAL, .35f, 0, .85f);
    for (float q : {-1.f, 1.f}) {
      for (float y : {lo + .05f, hi - .05f}) m.box({(a + b) * .5f, y, q * (w + .008f)}, {(b - a) * .5f + .01f, .055f, .012f});
      for (float x : {a, b}) m.box({x, (lo + hi) * .5f, q * w}, {.03f, (hi - lo) * .5f + .01f, .03f});
      for (int i = 1; i < 6; i++) m.box({lerp(a, b, i / 6.f), (lo + hi) * .5f, q * (w + .003f)}, {.006f, (hi - lo) * .5f, .004f});
    }
    m.st = S(0xc4c6c4, M_CORRUGATE, .5f);
    m.box({a - .012f, (lo + hi) * .5f + .02f, 0}, {.01f, (hi - lo) * .5f - .10f, w - .10f});
    m.st = S(0x6a6e72, M_METAL, .4f, 0, .8f);
    m.box({a - .035f, lo + .22f, 0}, {.02f, .035f, .13f});
    m.st = S(0x232629, M_METAL, .7f);
    for (float q : {-.38f, .38f}) m.box({-.5f, .72f, q}, {2.9f, .09f, .045f});
    m.box({a + .10f, .50f, 0}, {.05f, .05f, 1.0f});
    for (float q : {-.6f, .6f}) m.box({a + .10f, .68f, q}, {.035f, .18f, .035f});
    m.st = S(0x1a1a1c, M_RUBBER, .9f);
    for (float q : {-.84f, .84f}) m.box({-2.62f, .52f, q}, {.008f, .28f, .20f});
    m.st = S(0x9a9ea2, M_METAL, .3f, 0, .9f);
    m.cyl({-.75f, .62f, .78f}, {.15f, .62f, .78f}, .20f, .20f, 14);
    m.st = S(0x3a3e42, M_METAL, .6f);
    m.box({-.35f, .62f, -.80f}, {.38f, .19f, .16f});
    for (float q : {-1.f, 1.f}) {
      m.st = S(0xa81418, M_CARPAINT, .25f);
      m.box({a - .02f, lo - .10f, q * .85f}, {.03f, .06f, .13f});
      m.st = S(0xe07a18, M_CARPAINT, .25f);
      for (float x : {a + .1f, b - .1f}) m.box({x, hi - .05f, q * (w + .022f)}, {.05f, .018f, .006f});
      m.box({2.36f, 2.21f, q * .55f}, {.05f, .025f, .03f});
      vec3 o{(a + b) * .5f - 1.75f * q, lo + .55f, q * (w + .012f)};
      decal(m, o, {3.5f * q, 0, 0}, {0, 1.45f, 0}, tTruck);
      decal(m, {o.x + .2f * q, lo + .12f, q * (w + .016f)}, {1.5f * q, 0, 0}, {0, .62f, 0}, tTags[q > 0 ? 0 : 4]);
      decal(m, {o.x + 2.1f * q, lo + .16f, q * (w + .017f)}, {1.3f * q, 0, 0}, {0, .54f, 0}, tTags[q > 0 ? 6 : 3]);
    }
    decal(m, {a - .024f, lo + .5f, -.75f}, {0, 0, 1.5f}, {0, .62f, 0}, tTags[1]);
    decal(m, {a - .024f, lo + 1.25f, -.95f}, {0, 0, 1.25f}, {0, .52f, 0}, tTags[5]);
  }
  void parked(float x, float z, float yaw, int kind, unsigned tint = 0) {  // collision follows the hood, screens, roof and trunk
    MB m = mb(), g(&glass);
    m.X = g.X = mAt({x, 0, z}, yaw);
    car(m, kind, &g, tint);
    const CarSpec &s = carSpec(kind);
    vec3 f = yawDir(yaw), c{x, 0, z};
    bool sd = kind <= 2;
    auto bx = [&](float a, float b, float hz, float h, bool thin) {
      solid(SOL_BOX, c + f * ((a + b) * .5f), {(b - a) * .5f, 0, hz}, yaw, 0, h, h, SF_METAL, thin);
    };
    auto ramp = [&](float lo, float hi, float hz, float ya, float yb) {
      solid(SOL_WEDGE, c + f * ((lo + hi) * .5f), {fabsf(hi - lo) * .5f, 0, hz}, hi > lo ? yaw : yaw + PI, 0, ya, yb, SF_METAL, true);
    };
    float rf = s.roof + s.crown - .01f;
    if (sd) {
      bx(-2.72f, 1.0f, .93f, .975f, true);
      ramp(2.72f, 1.0f, .90f, .74f, .965f);
      bx(s.c1, s.a1, s.zr, rf, true);
      ramp(s.a0 + .1f, s.a1, .72f, s.belt, rf);
      ramp(s.c0 - .1f, s.c1, .72f, s.belt, rf);
    } else if (kind == 3) {
      bx(s.c0 - .06f, s.a1, .97f, rf, false);
      ramp(s.a0 + .1f, s.a1, .90f, s.belt, rf);
      ramp(2.76f, s.a0, .93f, .94f, 1.14f);
    } else {
      bx(-3.65f, .85f, 1.12f, 3.12f, false);
      bx(.85f, s.a1, .95f, rf, false);
      ramp(s.a0 + .1f, s.a1, .92f, 1.2f, rf);
      bx(2.3f, 3.08f, .94f, 1.17f, true);
    }
  }
  // ---- buildings ----  facade frame: local x = along the wall, y = up, z = out toward the viewer
  struct BStyle {
    unsigned wall, trim;
    Mat mat;
    int floors;
    float bay;
    int kind;
    bool escape;
    bool tower;
  };  // kind 0 tenement, 1 cast iron, 2 limestone, 3 warehouse
  static const int WIN_N = 22;
  inline static std::vector<vec4> tShop, tNeon;
  inline static vec4 tGate, tWin[WIN_N];
  static const std::vector<Shop> &shops() {
    static const std::vector<Shop> s = {{"LUCKY 7 DELI", "BEER * COLD CUTS * LOTTO * ATM", 0xf2c21a, 0xb3141b, 0x0d5c36, F_COND, 1, "OPEN 24 HRS", 0xff4a4a},
                                        {"NEEDLE DROP RECORDS", "VINYL  CD  TAPES  MIXES", 0x1c1c22, 0xf5a21c, 0xd8301f, F_FUTURA, 0, "VINYL", 0x40e0ff},
                                        {"GOLDEN STAR PIZZA", "SLICES * CALZONES * HOT HEROS", 0xc21d1d, 0xffffff, 0x1a7a3c, F_BRUSH, 2, "PIZZA", 0xff5030},
                                        {"CYBER LOUNGE", "INTERNET CAFE  $2/HR  FAX", 0x101a3a, 0x58f0d0, 0x7a50e0, F_FUTURA, 0, "INTERNET", 0x60ff90},
                                        {"REWIND VIDEO", "DVD & VHS RENTALS", 0x2a2a86, 0xffe04a, 0xe22a4a, F_IMPACT, 0, "VIDEO", 0xff50c0},
                                        {"DOWNTOWN BOARDS", "SKATE SHOP * DECKS * KICKS", 0x141414, 0xf2f2ee, 0xe8481f, F_IMPACT, 0, "SKATE", 0xffd040},
                                        {"PAGER PALACE", "PAGERS * CELL * PHONE CARDS", 0xe8481f, 0xffffff, 0x1f3f9a, F_COND, 0, "CELL", 0x50b0ff},
                                        {"SUNSHINE LAUNDROMAT", "WASH & FOLD * DROP OFF", 0x2f8fd0, 0xffffff, 0xf7e27a, F_ROCK, 1, "WASH", 0x80e0ff},
                                        {"JADE GARDEN", "CHINESE TAKE OUT  WE DELIVER", 0x0d6b3a, 0xffe04a, 0xb3141b, F_COPPER, 2, "OPEN", 0xff3030},
                                        {"1 HOUR PHOTO", "FILM * PASSPORT * CAMERAS", 0xf5d020, 0x1a1a1a, 0xd8301f, F_HELV, 0, "PHOTO", 0xffffff},
                                        {"FULTON HARDWARE", "KEYS * PAINT * PLUMBING", 0x8c2a1c, 0xf4ead0, 0x2a2a2a, F_ROCK, 1, "KEYS", 0xffb030},
                                        {"99c DREAMS", "TOYS * PARTY * HOUSEWARES", 0xe5186f, 0xffffff, 0xffe04a, F_FUTURA, 1, "SALE", 0xff60a0},
                                        {"FADE KINGS", "BARBER SHOP", 0xf4f0e4, 0x1c2c6a, 0xc21d1d, F_COPPER, 0, "CUTS", 0x60a0ff},
                                        {"CHECKS CASHED", "MONEY ORDERS * BILLS PAID", 0x1a7a3c, 0xffffff, 0xf5c518, F_COND, 0, "$ $ $", 0x60ff70},
                                        {"ORCHARD LIQUORS", "WINE * SPIRITS * COLD BEER", 0x4a1020, 0xf7e27a, 0x1c1c1c, F_COPPER, 0, "LIQUOR", 0xff4060},
                                        {"DOUBLE DONUT", "COFFEE * DONUTS * EGG ON A ROLL", 0xf4f0e4, 0xd8306a, 0xf28a30, F_ROCK, 1, "DONUTS", 0xff80c0},
                                        {"KICKS & CAPS", "SNEAKERS * FITTEDS * JERSEYS", 0x101014, 0x40d8f0, 0xd8301f, F_IMPACT, 0, "KICKS", 0x60f0ff},
                                        {"ELDRIDGE PAWN", "GOLD * GUITARS * WE BUY", 0xf5c518, 0x111111, 0x8a1a1a, F_COND, 0, "GOLD", 0xffd040},
                                        {"LUCKY NAILS", "MANICURE * PEDICURE * WAXING", 0xf7b8d0, 0x8a1a5a, 0xb0407a, F_BRUSH, 1, "NAILS", 0xff70d0},
                                        {"BOROUGH COMICS", "BACK ISSUES * CARDS * GAMES", 0x1f3f9a, 0xffe04a, 0xd8301f, F_IMPACT, 0, "COMICS", 0x60c0ff},
                                        {"INK & STEEL", "TATTOO * PIERCING * WALK-INS", 0x141414, 0xd8301f, 0x6a6a6a, F_COPPER, 0, "TATTOO", 0xff3030},
                                        {"LA FLOR BAKERY", "PAN DULCE * CAKES * CAFE", 0xe8862a, 0xfff6e0, 0x7a2a1a, F_BRUSH, 2, "PAN", 0xffb040},
                                        {"DELANCEY FABRICS", "SILK * TRIM * BY THE YARD", 0x2a4a3a, 0xf4ead0, 0xb8862a, F_ROCK, 1, "FABRIC", 0x80ffb0},
#include "world/ext/shops_ext.inc"
    };
    return s;
  }
  // Keep the citywide rotation stable when adding district-specific tenants.
  static int shopIndex(int seed, int district = -1) {
    static const auto byDistrict = [] {
      std::vector<std::vector<int>> groups(std::size(DS_NAME) + 1);
      const auto &list = shops();
      for (int i = 0; i < (int)list.size(); ++i) groups[list[i].district + 1].push_back(i);
      return groups;
    }();
    const auto &pool = byDistrict[district + 1].empty() ? byDistrict[0] : byDistrict[district + 1];
    return pool[(unsigned)seed % pool.size()];
  }
  static int shopArt(int k) {
    if (k >= 23) return shops()[k].display;
    return k == 21 ? 15 : k == 22 ? 21 : k;
  }
  static char roomKind(int si) {
    return si < 23 ? "sscnsscwcsssbcscssbsbcs"[si] : shops()[si].interior;
  }
  void paintShops() { pack(&Kit::shops_); }
  void shops_(Sheet &A) {
    tShop.clear();
    tNeon.clear();
    // Four extension signs or eight neon signs fit a 2040 px shelf with 8 px gutters.
    for (auto &s : shops()) {
      bool compact = tShop.size() >= 23;
      tShop.push_back(A.add(compact ? 504 : 672, compact ? 66 : 87, [&](Paint &p) {
        float scale = compact ? .63f : .84f;
        CGContextScaleCTM(p.g, scale, scale);
        p.w = 800;
        p.h = 104;
        p.all(s.bg);
        p.fill(s.trim, 0, 0, 800, 7);
        p.fill(s.trim, 0, 97, 800, 7);
        p.text(s.name, s.font, 83, 400, 61, s.fg, 752, 0, s.trim, 4);
        p.text(s.sub, F_HELV, 22, 400, 20, s.fg, 720);
      }));
    }
    for (auto &s : shops())
      tNeon.push_back(A.add(248, 100, [&](Paint &p) {
        p.text(s.neon, F_MARK, 74, 124, 50, s.neonCol, 224, 0, 0x141414, 14);
        p.text(s.neon, F_MARK, 74, 124, 50, s.neonCol, 224);
      }));
  }
  // What each shop puts in its window: goods on a shelf, painted once and hung just inside the glass.
  void paintWindows(Sheet &A) {
    for (int k = 0; k < WIN_N; k++)
      tWin[k] = A.add(400, 166, [&](Paint &p) {  // drawn on a 480 x 200 canvas
        CGContextScaleCTM(p.g, 400 / 480.f, .83f);
        p.w = 480;
        p.h = 200;
        Rng r(k * 13 + 3);
        unsigned hot[] = {0xd8301f, 0xf5c518, 0x1f5fae, 0x1a7a3c, 0xe5186f, 0xf28a30, 0x7a50e0, 0xf4f0e4};
        auto H = [&] { return hot[r.i(8)]; };
        const unsigned K = 0x17151a;
        auto shelf = [&](unsigned c, float y = 0) {
          p.fill(c, 0, y, 480, 12);
          p.fill(0x00, 0, y, 480, 3, .4f);
        };
        auto crate = [&](float x, float y, float w, float h, unsigned c) {
          p.fill(c, x, y, w, h);
          p.fill(0x0, x, y, w, 4, .35f);
          p.fill(0xffffff, x, y + h - 3, w, 3, .3f);
        };
        auto word = [&](const char *t, const char *f, float s, float x, float y, unsigned c, float mw) { p.text(t, f, s, x, y, c, mw, 0, K, 7); };
        switch (k) {
          case 0:
            shelf(0x6a4a2c);
            for (int i = 0; i < 12; i++)
              for (int j = 0; j < 3 - i % 3; j++) {
                crate(8 + i * 26.f, 12 + j * 34.f, 22, 32, H());
                p.fill(0xf4f0e4, 8 + i * 26.f, 22 + j * 34.f, 22, 9);
              }
            p.disc(0xd8a860, 400, 46, 64, 26);
            p.fill(0x7ab040, 340, 44, 120, 9);
            p.fill(0xd84a3a, 344, 36, 112, 9);
            p.disc(0xc89850, 400, 28, 62, 14);
            word("HEROS $4.50", F_MARK, 40, 380, 112, 0xf7e04a, 180);
            break;
          case 1:
            shelf(0x2a2a30);
            for (int i = 0; i < 6; i++) {
              float x = 12 + i * 78.f;
              unsigned c = H();
              p.disc(K, x + 48, 58, 34);
              p.disc(H(), x + 48, 58, 11);
              crate(x, 12, 62, 74, c);
              p.disc(0xf4f0e4, x + 31, 52, 19);
              p.fill(K, x + 8, 18, 46, 7);
            }
            for (int i = 0; i < 5; i++) {
              p.disc(K, 60 + i * 90.f, 146, 36);
              p.ring(0x4a4a52, 60 + i * 90.f, 146, 26, 2);
              p.disc(H(), 60 + i * 90.f, 146, 12);
            }
            break;
          case 2:
            shelf(0xd8d8d8);
            for (int i = 0; i < 4; i++) {
              float x = 62 + i * 118.f, y = 34 + (i % 2) * 48;
              p.fill(0xb8bcc0, x - 6, 12, 12, y - 20);
              p.disc(0xb0803c, x, y, 54, 15);
              p.disc(0xf0c050, x, y + 3, 47, 11);
              for (int j = 0; j < 7; j++) p.disc(0xb83020, x + r.r(-36, 36), y + 3 + r.r(-6, 6), 6, 3);
            }
            word("$1.50 A SLICE", F_IMPACT, 50, 240, 158, 0xffe04a, 420);
            break;
          case 3:
            shelf(0x3a3a44);
            for (int i = 0; i < 5; i++) {
              float x = 10 + i * 94.f;
              crate(x, 30, 78, 66, 0xd8d0b8);
              p.fill(0x143a6a, x + 8, 42, 62, 46);
              p.fill(0x7ad0f0, x + 12, 70, 40, 5);
              p.fill(0x7ad0f0, x + 12, 58, 52, 4);
              p.fill(0xc8c0a8, x + 14, 12, 50, 18);
            }
            word("56K = OLD NEWS   DSL HERE", F_COND, 40, 240, 148, 0x60ff90, 450);
            break;
          case 4:
            shelf(0x26264a);
            for (int i = 0; i < 15; i++) {
              crate(8 + i * 31.f, 12, 27, 48, H());
              p.fill(0xf4f0e4, 12 + i * 31.f, 22, 19, 9);
            }
            for (int i = 0; i < 6; i++) {
              unsigned c = H();
              crate(14 + i * 78.f, 72, 60, 88, c);
              star(p, 0xffe9a8, 44 + i * 78.f, 124, 20, 5 + i % 3);
              p.fill(K, 20 + i * 78.f, 82, 48, 12);
            }
            word("NEW RELEASES", F_IMPACT, 34, 240, 180, 0xffe04a, 440);
            break;
          case 5:
            shelf(0x4a3a2c);
            for (int i = 0; i < 11; i++) {
              float x = 26 + i * 28.f;
              unsigned c = H();
              p.disc(c, x, 176, 11);
              p.disc(c, x, 84, 11);
              p.fill(c, x - 11, 84, 22, 92);
              p.fill(H(), x - 11, 114, 22, 26);
              star(p, K, x, 152, 7);
              for (float y : {96.f, 164.f}) p.disc(0xe8e4dc, x, y, 2);
            }
            for (int i = 0; i < 4; i++) {
              float x = 340 + (i % 2) * 70.f, y = 12 + (i / 2) * 56.f;
              unsigned c = H();
              p.poly(c, {{x, y}, {x + 58, y}, {x + 56, y + 14}, {x + 30, y + 20}, {x + 18, y + 34}, {x, y + 32}});
              p.fill(0xf4f0e4, x, y, 58, 6);
            }
            for (int i = 0; i < 9; i++) p.disc(i & 1 ? 0xf4f0e4 : 0xf5c518, 24 + i * 32.f, 40, 12);
            for (int i = 0; i < 9; i++) p.disc(K, 24 + i * 32.f, 40, 4);
            word("DECKS $45", F_MARK, 38, 408, 152, 0xffd040, 134);
            break;
          case 6:
            shelf(0x1f3f9a);
            for (int i = 0; i < 11; i++) {
              float x = 12 + i * 42.f;
              crate(x, 14, 24, 56, i & 1 ? 0x2a2c34 : 0xa8b0b8);
              p.fill(0x9ad0a0, x + 4, 44, 16, 18);
              for (int j = 0; j < 9; j++) p.fill(0xf4f0e4, x + 4 + (j % 3) * 6, 20 + (j / 3) * 7.f, 4, 4);
              p.line(K, x + 20, 70, x + 20, 84, 4);
            }
            for (int i = 0; i < 7; i++) {
              crate(16 + i * 66.f, 100, 46, 28, 0x24262c);
              p.fill(0xa8c890, 22 + i * 66.f, 112, 26, 11);
            }
            word("FREE BEEPER W/ PLAN", F_IMPACT, 42, 240, 164, 0xffffff, 440);
            break;
          case 7:
            for (int i = 0; i < 6; i++) {
              float x = 4 + i * 79.f;
              crate(x, 0, 74, 104, 0xe8ecee);
              p.disc(0x9aa4aa, x + 37, 46, 30);
              p.disc(0x3a5a70, x + 37, 46, 23);
              p.disc(H(), x + 31, 38, 12, 8);
              p.disc(H(), x + 44, 42, 9, 7);
              p.fill(0x6a747a, x + 8, 88, 58, 9);
            }
            word("WASH $1.25   DRY 25c", F_ROCK, 38, 240, 150, 0xffffff, 440);
            break;
          case 8:
            p.fill(0x9aa0a4, 0, 184, 480, 6);
            for (int i = 0; i < 7; i++) {
              float x = 32 + i * 40.f;
              p.line(0x9aa0a4, x, 186, x, 160, 3);
              p.disc(0x9a4a1c, x, 124, 15, 34);
              p.disc(0xb8602a, x - 4, 130, 7, 24);
              p.line(0x8a3e18, x, 160, x + 3, 148, 7);
            }
            shelf(0xb3141b);
            for (int i = 0; i < 6; i++) {
              float x = 12 + i * 48.f;
              p.poly(0xf4f0e4, {{x + 5, 12}, {x + 35, 12}, {x + 40, 48}, {x, 48}});
              p.fill(0xb3141b, x + 12, 22, 16, 14);
            }
            p.disc(0xf4f0e4, 400, 52, 34, 40);
            p.disc(0xf4f0e4, 400, 104, 32, 27);
            p.poly(0xf4f0e4, {{372, 112}, {374, 142}, {394, 126}});
            p.poly(0xf4f0e4, {{428, 112}, {426, 142}, {406, 126}});
            p.disc(K, 389, 106, 4);
            p.disc(K, 411, 106, 4);
            p.fill(0xb3141b, 372, 78, 56, 7);
            p.disc(0xf5c518, 400, 72, 9);
            p.disc(0xf4f0e4, 438, 122, 11, 24);
            break;
          case 9:
            shelf(0x2a2a2a);
            for (int i = 0; i < 9; i++) {
              crate(10 + i * 34.f, 12, 28, 34, i & 1 ? 0xf5c518 : 0x1a7a3c);
              p.fill(0xd8301f, 10 + i * 34.f, 24, 28, 9);
            }
            for (int i = 0; i < 5; i++) {
              crate(12 + i * 62.f, 60, 52, 66, 0x5a3a22);
              p.fill(0x9ac8e0, 18 + i * 62.f, 66, 40, 54);
              p.disc(0xe0b088, 38 + i * 62.f, 98, 11);
              p.fill(H(), 26 + i * 62.f, 66, 24, 20);
            }
            crate(340, 20, 124, 76, 0x24262a);
            p.disc(0x8a9096, 402, 56, 32);
            p.disc(0x18283a, 402, 56, 23);
            p.disc(0x6a90b0, 394, 64, 7);
            p.fill(0x24262a, 372, 96, 50, 16);
            word("2 FOR 1 PRINTS", F_HELV, 38, 240, 160, 0xffffff, 440);
            break;
          case 10:
            shelf(0x5a3a24);
            for (int i = 0; i < 7; i++) {
              float x = 10 + i * 40.f;
              crate(x, 12, 34, 38, 0xc8ccd0);
              p.fill(H(), x, 20, 34, 20);
            }
            for (int i = 0; i < 6; i++) {
              float x = 16 + i * 40.f;
              crate(x, 52, 34, 34, 0xc8ccd0);
              p.fill(H(), x, 58, 34, 18);
            }
            p.line(0xb07838, 330, 20, 330, 130, 9);
            p.fill(0x6a7076, 306, 126, 50, 18);
            p.poly(0xb8bcc0, {{370, 24}, {470, 60}, {470, 78}, {370, 78}});
            p.fill(0x8a5a2a, 440, 78, 34, 40);
            p.line(0xd8301f, 390, 110, 420, 176, 9);
            p.disc(0x8a9096, 424, 182, 13);
            word("KEYS MADE", F_ROCK, 40, 150, 142, 0xffb030, 270);
            break;
          case 11:
            shelf(0xffe04a);
            for (int i = 0; i < 9; i++) {
              unsigned c = H();
              if (i % 3 == 0) {
                p.disc(c, 30 + i * 52.f, 40, 28);
                p.fill(0xffffff, 4 + i * 52.f, 36, 52, 8);
              } else if (i % 3 == 1) {
                crate(6 + i * 52.f, 12, 44, 58, c);
                star(p, 0xffffff, 28 + i * 52.f, 42, 17);
              } else {
                p.disc(c, 28 + i * 52.f, 32, 19, 21);
                p.disc(c, 28 + i * 52.f, 66, 15);
                p.disc(c, 16 + i * 52.f, 79, 6);
                p.disc(c, 40 + i * 52.f, 79, 6);
              }
            }
            for (int i = 0; i < 10; i++) {
              float x = 26 + i * 47.f, y = 142 + 20 * sinf(i * 2.1f);
              p.line(0xf4f0e4, x, y - 20, x + 3, y - 52, 1.5f);
              p.disc(H(), x, y, 17, 21);
            }
            break;
          case 12:
            for (float x : {24.f, 456.f}) {
              p.fill(0xf4f0e4, x - 14, 10, 28, 150);
              CGContextSaveGState(p.g);
              CGContextClipToRect(p.g, CGRectMake(x - 14, 10, 28, 150));
              for (int i = -2; i < 9; i++) {
                p.line(i & 1 ? 0xc21d1d : 0x1f3f9a, x - 20, i * 22.f, x + 20, i * 22.f + 28, 8);
              }
              CGContextRestoreGState(p.g);
              p.disc(0xc8ccd0, x, 164, 17, 11);
              p.disc(0xc8ccd0, x, 8, 17, 8);
            }
            for (int i = 0; i < 5; i++) {
              float x = 90 + i * 74.f;
              crate(x - 28, 76, 56, 72, 0xe8d8b8);
              p.disc(0x8a5a3a, x, 104, 15, 20);
              p.disc(K, x, 122, 17, 11);
              if (i & 1) p.fill(K, x - 17, 112, 34, 8);
            }
            word("FADES $8   SHAPE UP $5", F_COND, 42, 240, 38, 0xffffff, 370);
            break;
          case 13:
            p.fill(0x1a7a3c, 0, 0, 480, 200);
            p.frame(0xf5c518, 8, 6);
            p.text("CHECKS CASHED", F_IMPACT, 60, 240, 150, 0xffffff, 430);
            p.text("1.4%  OPEN LATE", F_IMPACT, 48, 240, 94, 0xf5c518, 430);
            p.text("LOTTO * BUS PASS * PHONE CARDS", F_COND, 30, 240, 40, 0xffffff, 430);
            break;
          case 14:
            shelf(0x3a2418);
            shelf(0x3a2418, 100);
            for (int j = 0; j < 2; j++)
              for (int i = 0; i < 17; i++) {
                float x = 14 + i * 28.f, y = 12 + j * 100.f, h = r.r(38, 52);
                unsigned c[] = {0x2a5a2c, 0x7a3a14, 0xb8c8c0, 0x4a1018, 0xc88a2a};
                unsigned q = c[r.i(5)];
                p.fill(q, x - 9, y, 18, h);
                p.poly(q, {{x - 9, y + h}, {x + 9, y + h}, {x + 4, y + h + 11}, {x - 4, y + h + 11}});
                p.fill(q, x - 4, y + h + 9, 8, 18);
                p.fill(H(), x - 4, y + h + 24, 8, 6);
                p.fill(0xf0e6cc, x - 9, y + 12, 18, 16);
              }
            break;
          case 15:
            for (int j = 0; j < 2; j++) {
              shelf(0xc8ccd0, j * 84.f);
              for (int i = 0; i < 8; i++) {
                float x = 34 + i * 59.f, y = 30 + j * 84.f;
                unsigned c[] = {0xf28ab0, 0x6a3a1c, 0xf4e8c8, 0xe0a050};
                p.disc(0xf4f0e4, x, y - 14, 28, 6);
                if ((i + j) % 4 == 3) {
                  p.disc(0xf4e8d8, x, y + 4, 25, 20);
                  p.disc(0xd8306a, x, y + 26, 6);
                } else {
                  p.disc(0xc88a44, x, y, 24, 17);
                  p.disc(c[(i + j) % 4], x, y + 3, 23, 14);
                  p.disc(0x5a3a20, x, y + 3, 7, 4);
                  for (int q = 0; q < 6; q++) p.fill(H(), x + r.r(-18, 16), y + 3 + r.r(-8, 9), 4, 2);
                }
              }
            }
            word("HOT COFFEE 60c", F_ROCK, 38, 240, 180, 0xffffff, 420);
            break;
          case 16:
            for (int j = 0; j < 3; j++) {
              shelf(0x2a2a34, j * 62.f);
              for (int i = 0; i < 7; i++) {
                float x = 8 + i * 68.f, y = 12 + j * 62.f;
                unsigned c = H();
                if (j == 2) {
                  p.disc(c, x + 26, y + 14, 23, 20);
                  p.fill(c, x + 28, y + 6, 32, 6);
                  p.fill(0xffffff, x + 20, y + 14, 12, 9);
                } else {
                  p.poly(c, {{x, y}, {x + 58, y}, {x + 56, y + 14}, {x + 32, y + 20}, {x + 18, y + 34}, {x, y + 32}});
                  p.fill(0xf4f0e4, x, y, 58, 7);
                  p.line(0xffffff, x + 14, y + 12, x + 40, y + 16, 4);
                }
              }
            }
            break;
          case 17:
            shelf(0x7a1a1a);
            for (int i = 0; i < 4; i++) {
              float x = 50 + i * 66.f;
              unsigned c = H();
              p.disc(c, x, 48, 27, 23);
              p.disc(c, x, 84, 20, 18);
              p.disc(K, x, 62, 8);
              p.fill(0x7a4a24, x - 4, 84, 8, 80);
              p.fill(0x3a2412, x - 8, 160, 16, 24);
            }
            for (int i = 0; i < 9; i++) {
              p.ring(0xf5c518, 332 + (i % 3) * 52.f, 34 + (i / 3) * 36.f, 11, 5);
            }
            word("WE BUY GOLD", F_IMPACT, 40, 392, 166, 0xf5c518, 160);
            break;
          case 18:
            shelf(0xf7b8d0);
            for (int i = 0; i < 15; i++) {
              float x = 18 + i * 32.f;
              unsigned c = i % 3 == 0 ? 0xd8306a : i % 3 == 1 ? 0xb3141b : 0xe07ad0;
              p.fill(c, x - 9, 12, 18, 24);
              p.fill(K, x - 5, 36, 10, 26);
            }
            p.disc(0xe8b890, 240, 96, 60, 24);
            for (int i = 0; i < 4; i++) {
              p.line(0xe8b890, 280, 88 + i * 11.f, 366, 84 + i * 17.f, 13);
              p.disc(0xd8306a, 370, 84 + i * 17.f, 12, 6);
            }
            p.fill(0xe8b890, 60, 82, 140, 30);
            word("MANI PEDI $17", F_BRUSH, 52, 170, 164, 0xffffff, 300);
            break;
          case 19:
            for (int j = 0; j < 2; j++) {
              shelf(0x26264a, j * 98.f);
              for (int i = 0; i < 8; i++) {
                float x = 8 + i * 59.f, y = 12 + j * 98.f;
                crate(x, y, 50, 74, H());
                star(p, 0xffe04a, x + 25, y + 32, 22, 8, .6f);
                p.fill(0xf4f0e4, x + 3, y + 58, 44, 12);
                p.fill(0xd8301f, x + 7, y + 61, 36, 6);
                p.disc(K, x + 25, y + 32, 9, 12);
              }
            }
            break;
          case 20:
            for (int i = 0; i < 6; i++) {
              float x = 8 + i * 79.f;
              crate(x, 24 + (i & 1) * 14.f, 70, 140, 0xf4ead0);
              float cx = x + 35, cy = 124 + (i & 1) * 14.f;
              unsigned red = 0xc21d1d, ink = 0x1f3a5a;
              if (i % 3 == 0) {
                p.disc(red, cx - 11, cy, 14);
                p.disc(red, cx + 11, cy, 14);
                p.poly(red, {{cx - 24, cy - 4}, {cx + 24, cy - 4}, {cx, cy - 34}});
                p.fill(0xf5c518, cx - 30, cy - 16, 60, 11);
                p.text("MOM", F_ROCK, 11, cx, cy - 10, K, 50);
              } else if (i % 3 == 1) {
                p.disc(0xf4f0e4, cx, cy - 6, 25, 24);
                p.ring(K, cx, cy - 6, 25, 3);
                p.disc(K, cx - 9, cy - 4, 7);
                p.disc(K, cx + 9, cy - 4, 7);
                p.fill(K, cx - 14, cy - 30, 28, 5);
                p.fill(0xf4f0e4, cx - 13, cy - 36, 26, 10);
              } else {
                p.poly(ink, {{cx - 6, cy + 24}, {cx + 6, cy + 24}, {cx, cy - 40}});
                p.fill(0xf5c518, cx - 18, cy + 18, 36, 7);
                p.fill(red, cx - 5, cy + 24, 10, 16);
              }
              star(p, ink, cx - 16, cy - 64, 11);
              star(p, red, cx + 16, cy - 64, 11, 4, .3f);
            }
            word("WALK-INS WELCOME", F_COPPER, 24, 240, 186, 0xff3030, 440);
            break;
          default:
            shelf(0x6a4a2c);
            for (int i = 0; i < 12; i++) {
              float x = 10 + i * 39.f, h = r.r(110, 170);
              unsigned c = H();
              p.fill(c, x, 12, 32, h);
              p.disc(c, x + 16, 12 + h, 16, 7);
              p.disc(0xe8d8b8, x + 16, 12 + h, 6, 3);
              for (int q = 0; q < 5; q++)
                if (i % 3 == 0)
                  p.fill(0xffffff, x, 24 + q * 22.f, 32, 5, .5f);
                else if (i % 3 == 1)
                  p.disc(0xffffff, x + 16, 28 + q * 22.f, 5, 5, .6f);
            }
            break;
        }
      });
  }
  MB facade(vec3 o, vec3 r, vec3 n) {
    MB m = mb();
    m.X.m[0] = r.x;
    m.X.m[1] = r.y;
    m.X.m[2] = r.z;
    m.X.m[4] = 0;
    m.X.m[5] = 1;
    m.X.m[6] = 0;
    m.X.m[8] = n.x;
    m.X.m[9] = n.y;
    m.X.m[10] = n.z;
    m.X.m[12] = o.x;
    m.X.m[13] = o.y;
    m.X.m[14] = o.z;
    return m;
  }

  void windowAt(MB &m, float x, float y, float w, float h, int kind, unsigned trim, int bay, float floorY, Rng &r,
                int hash) {  // recess, sash, sill, lintel, glass
    const float dp = .2f;
    float x1 = x + w, y1 = y + h;
    Finish wall = m.st;
    m.quad({x, y, 0}, {x, y, -dp}, {x, y1, -dp}, {x, y1, 0});
    m.quad({x1, y, -dp}, {x1, y, 0}, {x1, y1, 0}, {x1, y1, -dp});
    const float head = kind == 0 ? -.02f : 0.f;  // the lintel's underside covers the last of the reveal
    m.quad({x, y1, -dp}, {x1, y1, -dp}, {x1, y1, head}, {x, y1, head});
    m.st = S(trim, M_STONE, .8f, 0, 1);
    m.bbox({x - .08f, y - .1f, -dp}, {x1 + .08f, y, .09f}, 16);
    if (kind == 0) {
      m.bbox({x - .12f, y1, -.02f}, {x1 + .12f, y1 + .22f, .05f}, 16);
      if (hash & 1) m.bbox({x + w * .5f - .1f, y1 - .02f, 0}, {x + w * .5f + .1f, y1 + .28f, .09f}, 16);
    } else if (kind == 2) {
      m.bbox({x - .12f, y1, -.02f}, {x1 + .12f, y1 + .14f, .10f}, 16);
      for (float s : {x - .12f, x1}) m.bbox({s, y, -.02f}, {s + .12f, y1, .05f}, 16);
    }
    Finish fr = S(kind == 3 ? 0x2c3230 : kind == 1 ? 0x3a4440 : 0xd8d2c4, M_PLAIN, .5f);
    m.st = fr;
    float t = .045f, z = -dp + .05f;
    m.bbox({x, y, -dp}, {x + t, y1, z}, 29);
    m.bbox({x1 - t, y, -dp}, {x1, y1, z}, 30);
    m.bbox({x, y1 - t, -dp}, {x1, y1, z}, 27);
    m.bbox({x, y, -dp}, {x1, y + t, z}, 23);
    if (kind == 3) {
      for (int i = 1; i < 4; i++) m.bbox({x + w * i / 4 - .015f, y, -dp}, {x + w * i / 4 + .015f, y1, z - .01f}, 28);
      for (int i = 1; i < 4; i++) m.bbox({x, y + h * i / 4 - .015f, -dp}, {x1, y + h * i / 4 + .015f, z - .01f}, 19);
    } else
      m.bbox({x, y + h * .5f - .025f, -dp}, {x1, y + h * .5f + .025f, z + .015f}, 19);
    m.st = S(0xffffff, M_WINDOW, .1f);
    float u0 = bay * 3.1f + (3.1f - w) * .5f + hash * 31.f;
    m.quadUV({x, y, -dp + .02f}, {x1, y, -dp + .02f}, {x1, y1, -dp + .02f}, {x, y1, -dp + .02f}, {u0, y - floorY, u0 + w, y1 - floorY});
    float q = r.f(), cx = x + w * .5f;
    if (kind != 1 && q < .17f)
      acUnit(m, cx, y, -dp);
    else if (kind == 0 && q < .24f) {
      m.st = S(0x7a4a2c, M_WOOD, .8f);
      m.bbox({x - .02f, y, .02f}, {x1 + .02f, y + .2f, .24f}, 16);
      foliage(m, {cx, y + .3f, .14f}, {w * .5f, .14f, .1f}, 26, r, .11f, .35f);
    }
    m.st = wall;
  }
  static void acUnit(MB &m, float cx, float y, float zb) {
    m.st = S(0xb8b4a4, M_PLAIN, .6f);
    m.bbox({cx - .32f, y, zb}, {cx + .32f, y + .42f, .30f}, 16);
    m.st = S(0x6a6a62, M_CORRUGATE, .7f);
    m.bbox({cx - .28f, y + .05f, .30f}, {cx + .28f, y + .37f, .305f}, 31);
    m.st = S(0x2a2c2c, M_METAL, .6f);
    m.bbox({cx - .3f, y - .034f, 0}, {cx + .3f, y - .004f, .28f}, 16);
  }
  // Leaf cards scattered in an ellipsoid; flower = share of coloured ones.
  static void foliage(MB &m, vec3 c, vec3 h, int n, Rng &r, float size, float flower = 0) {
    for (int i = 0; i < n; i++) {
      vec3 p = c + r.dir() * h * r.r(.3f, 1), nn = norm(r.dir() + vec3{0, .8f, 0}), u = norm(cross(nn, r.dir())), w = cross(nn, u);
      float s = r.r(.6f, 1.1f) * size;
      static const unsigned fc[] = {0xd8566a, 0xf0a030, 0xe8e0d0};
      m.st = S(r.chance(flower) ? rgb(fc[r.i(3)]) : rgb(0x4c6e2c) * r.r(.7f, 1.3f), M_LEAF);
      m.quadUV(p - u * s - w * s, p + u * s - w * s, p + u * s + w * s, p - u * s + w * s, {0, 0, 1, 1});
    }
  }
  // Climbing vine on a wall: thins out toward the top and sides.
  static void vine(MB &m, float x, float y, float w, float h, int n, int seed) {
    Rng r(seed);
    m.st = S(0x4a3a2a, M_WOOD, .9f);
    for (int k = 0; k < 4; k++) {
      vec3 a{x + w * (.3f + .13f * k), y, .02f};
      for (int i = 0; i < 6; i++) {
        vec3 b = a + vec3{r.r(-.10f, .10f) * w, h * r.r(.09f, .16f), 0};
        m.cyl(a, b, .022f - i * .003f, .019f - i * .003f, 4, false);
        a = b;
      }
    }
    for (int i = 0; i < n; i++) {
      float v = r.f() * r.f() * 1.2f, sp = (1 - v * .55f) * .5f;
      vec3 p{x + w * (.5f + r.r(-sp, sp) + .12f * sinf(v * 9)), y + h * std::min(v, 1.f), r.r(.02f, .16f)}, nn = norm(vec3{r.r(-.6f, .6f), r.r(-.1f, .7f), 1}),
                                                                                                            u = norm(cross(nn, r.dir())), q = cross(nn, u);
      float s = r.r(.12f, .24f);
      float k = r.r(.65f, 1.25f);
      m.st = S(r.chance(.2f) ? rgb(0xa8481f) * k : rgb(0x55722e) * k, M_LEAF);
      m.quadUV(p - u * s - q * s, p + u * s - q * s, p + u * s + q * s, p - u * s + q * s, {(float)r.i(9), (float)r.i(9), 0, 0});
      auto &V = m.out->v;
      size_t e = V.size();
      V[e - 3].uv = {V[e - 4].uv.x + 1, V[e - 4].uv.y};
      V[e - 2].uv = {V[e - 4].uv.x + 1, V[e - 4].uv.y + 1};
      V[e - 1].uv = {V[e - 4].uv.x, V[e - 4].uv.y + 1};
    }
  }
  struct Op {
    float x, w;
    int t;
  };  // opening in a wall: 0 window, 1 bricked up, 2 boarded, 3 glass block
  // One storey of wall with openings cut into it, left to right.
  void band(MB &m, float xa, float xb, float y, float F, float sill, float wh, const std::vector<Op> &ops, unsigned trim, int kind, Rng &r, int hash) {
    Finish wall = m.st;
    m.quad({xa, y, 0}, {xb, y, 0}, {xb, y + sill, 0}, {xa, y + sill, 0});
    m.quad({xa, y + sill + wh, 0}, {xb, y + sill + wh, 0}, {xb, y + F, 0}, {xa, y + F, 0});
    float x = xa, y0 = y + sill, y1 = y0 + wh;
    int bay = 0;
    for (auto &o : ops) {
      m.st = wall;
      m.quad({x, y0, 0}, {o.x, y0, 0}, {o.x, y1, 0}, {x, y1, 0});
      x = o.x + o.w;
      if (o.t == 0) {
        windowAt(m, o.x, y0, o.w, wh, kind, trim, bay++, y, r, hash);
        continue;
      }
      const float dp = .07f;
      m.quad({o.x, y0, 0}, {o.x, y0, -dp}, {o.x, y1, -dp}, {o.x, y1, 0});
      m.quad({x, y0, -dp}, {x, y0, 0}, {x, y1, 0}, {x, y1, -dp});
      m.quad({o.x, y1, -dp}, {x, y1, -dp}, {x, y1, 0}, {o.x, y1, 0});
      m.st = o.t == 1 ? S(rgb(r.chance(.5f) ? 0x9a8678 : 0x7c5a48), M_BRICK, .9f) : o.t == 2 ? S(0x9a7a50, M_PLY, .8f) : S(0x8fb0a8, M_PANE, .3f);
      if (o.t == 3) m.st = S(0x9cb8b0, M_STONE, .25f, 0, 0);
      m.quad({o.x, y0, -dp}, {x, y0, -dp}, {x, y1, -dp}, {o.x, y1, -dp});
      m.st = S(trim, M_STONE, .8f, 0, 1);
      m.bbox({o.x - .08f, y0 - .1f, -dp}, {x + .08f, y0, .08f}, 16);
      m.bbox({o.x - .12f, y1, -.02f}, {x + .12f, y1 + .2f, .05f}, 16);
    }
    m.st = wall;
    m.quad({x, y0, 0}, {xb, y0, 0}, {xb, y1, 0}, {x, y1, 0});
  }
  void gateTags(MB &m, float x, float y, float w, float h, float z, int k) {
    float s = std::min(w * .72f, h * 1.55f);
    decal(m, {x + (w - s) * .35f, y + h * .40f, z}, {s, 0, 0}, {0, s * .417f, 0}, tTags[k & 7]);
    decal(m, {x + w - s * .62f, y + h * .10f, z}, {s * .55f, 0, 0}, {0, s * .23f, 0}, tTags[(k + 3) & 7]);
  }
  static void downpipe(MB &m, float x, float y0, float y1) {
    m.st = S(0x5a4a40, M_METAL, .6f);
    m.cyl({x, y0, .1f}, {x, y1, .1f}, .055f, .055f, 8, false);
    for (float y = y0 + .8f; y < y1; y += 2.6f) m.box({x, y, .06f}, {.085f, .03f, .06f}, 16);
    m.bbox({x - .13f, y1 - .1f, 0}, {x + .13f, y1 + .22f, .24f}, 16);
  }
  void fireEscape(MB &m, float x, float w, float base, int floors, float fh, int seed = 1) {
    Rng r(seed);
    Finish ir = S(0x1d2322, M_METAL, .6f, 0, .15f);
    m.st = ir;
    const float D = 1.05f;
    const int side = 12;  // side: bars skip their hidden end caps
    for (int f = 0; f < floors; f++) {
      float y = base + f * fh + .55f;
      for (int i = 0; i < 8; i++) m.bbox({x, y - .02f, .05f + D * i / 8}, {x + w, y + .01f, .05f + D * i / 8 + .06f}, 3);
      m.bbox({x, y - .09f, D}, {x + w, y - .02f, D + .05f});
      for (float s : {x, x + w - .05f}) {
        m.bbox({s, y - .09f, 0}, {s + .05f, y - .02f, D});
        m.cyl({s + .025f, y - .05f, D}, {s + .025f, y - .8f, .02f}, .018f, .018f, 5, false);
      }
      for (float h : {.45f, .9f}) {
        m.bbox({x, y + h, D}, {x + w, y + h + .03f, D + .03f}, 3);
        for (float s : {x, x + w - .03f}) m.bbox({s, y + h, 0}, {s + .03f, y + h + .03f, D}, 48);
      }
      int n = (int)(w / .19f);
      for (int i = 0; i <= n; i++) m.bbox({x + w * i / n - .009f, y, D + .005f}, {x + w * i / n + .009f, y + .9f, D + .023f}, side);
      for (int i = 1; i < 6; i++)
        for (float s : {x, x + w - .02f}) m.bbox({s, y, D * i / 6}, {s + .016f, y + .9f, D * i / 6 + .016f}, side);
      if (f + 1 < floors) {
        bool fl = f & 1;
        vec3 a{fl ? x + w - .35f : x + .35f, y, .72f}, b{fl ? x + .8f : x + w - .8f, y + fh, .72f};
        for (float s : {-.22f, .22f}) {
          m.cyl(a + vec3{0, 0, s}, b + vec3{0, 0, s}, .025f, .025f, 5, false);
          m.cyl(a + vec3{0, .8f, s}, b + vec3{0, .8f, s}, .014f, .014f, 5, false);
        }
        for (int i = 1; i < 12; i++) {
          vec3 q = lerp(a, b, i / 12.f);
          m.box(q, {.07f, .012f, .22f});
        }
      } else {
        for (float s : {.3f, .6f}) m.cyl({x + w * .5f + s, y, .1f}, {x + w * .5f + s, y + fh + .6f, .1f}, .018f, .018f, 5, false);
        for (int i = 0; i < 12; i++) m.cyl({x + w * .5f + .3f, y + i * .33f, .1f}, {x + w * .5f + .6f, y + i * .33f, .1f}, .012f, .012f, 4, false);
      }
      // what people keep out there: plants, laundry on the rail, a dish, a chair
      int k = r.i(6);
      if (k == 0)
        for (int i = 0; i < 3; i++) {
          float px = x + .5f + i * .42f;
          m.st = S(0xa8583a, M_PLAIN, .8f);
          m.cyl({px, y, .85f}, {px, y + .2f, .85f}, .08f, .11f, 8);
          foliage(m, {px, y + .36f, .85f}, {.15f, .18f, .13f}, 14, r, .10f, .2f);
          m.st = ir;
        }
      else if (k == 1) {
        static const unsigned cl[] = {0xe8e2d2, 0x3a5a9a, 0xb83a3a, 0xe0b84a, 0x5a8a6a};
        for (int i = 0; i < 4; i++) {
          float px = x + .4f + i * std::min(.7f, (w - .8f) / 4);
          m.st = S(cl[r.i(5)], M_CLOTH, .9f);
          float h = r.r(.45f, .75f);
          patch(m, 3, 2, [&](float u, float v) { return vec3{px + u * .5f, y + .94f - v * h, D + .045f + .02f * sinf(u * 9 + i) * v}; });
        }
        m.st = ir;
      } else if (k == 2)
        dish(m, {x + w - .4f, y + .9f, D}, .32f, r.r(-.4f, .4f));
      m.st = ir;
    }
    float y = base + .55f;
    for (float s : {.3f, .7f}) m.cyl({x + s, y - 1.7f, D - .1f}, {x + s, y + .9f, D - .1f}, .02f, .02f, 5, false);
    for (int i = 0; i < 8; i++) m.cyl({x + .3f, y - 1.6f + i * .33f, D - .1f}, {x + .7f, y - 1.6f + i * .33f, D - .1f}, .013f, .013f, 4, false);
  }
  static void dish(MB &m, vec3 p, float r, float a) {
    m.st = S(0x8c9296, M_METAL, .5f);
    m.cyl(p, p + vec3{0, .28f, 0}, .018f, .018f, 5, false);
    vec3 d = norm(vec3{sinf(a), .55f, cosf(a)}), c = p + vec3{0, .36f, 0} + d * .06f;
    m.st = S(0xd4d6d4, M_PLAIN, .5f);
    lathe(m, c, d, {{0, 0}, {r * .55f, .03f}, {r, .10f}}, 14);
    m.st = S(0x55595c, M_METAL, .5f);
    m.cyl(c - vec3{0, r * .9f, 0} + d * .06f, c + d * .34f, .009f, .009f, 4, false);
    m.box(c + d * .34f, {.03f, .03f, .035f});
  }
  void waterTower(vec3 p, float s) {
    Fracture::Fixture tank(mesh, p);
    MB m = mb();
    m.X = mAt(p);
    m.st = S(0x23282a, M_METAL, .7f);
    for (int i = 0; i < 4; i++) {
      float a = PI / 4 + i * PI / 2;
      m.cyl({cosf(a) * 1.5f * s, 0, sinf(a) * 1.5f * s}, {cosf(a) * 1.3f * s, 3.4f * s, sinf(a) * 1.3f * s}, .09f, .09f, 6, false);
      float b = a + PI / 2;
      m.cyl({cosf(a) * 1.45f * s, .6f * s, sinf(a) * 1.45f * s}, {cosf(b) * 1.33f * s, 3.f * s, sinf(b) * 1.33f * s}, .04f, .04f, 5, false);
      m.cyl({cosf(b) * 1.45f * s, .6f * s, sinf(b) * 1.45f * s}, {cosf(a) * 1.33f * s, 3.f * s, sinf(a) * 1.33f * s}, .04f, .04f, 5, false);
    }
    m.box({0, 3.45f * s, 0}, {1.6f * s, .08f, 1.6f * s});
    m.st = S(0x6a4a34, M_WOOD, .9f);
    m.cyl({0, 3.5f * s, 0}, {0, 6.6f * s, 0}, 1.65f * s, 1.55f * s, 22);
    m.st = S(0x2a2624, M_METAL, .8f);
    for (int i = 0; i < 6; i++) {
      float y = (3.8f + i * .5f) * s;
      m.cyl({0, y, 0}, {0, y + .05f, 0}, 1.67f * s, 1.67f * s, 22, false);
    }
    m.st = S(0x3c3834, M_ROOF);
    m.cyl({0, 6.6f * s, 0}, {0, 7.9f * s, 0}, 1.75f * s, .05f, 22);
    m.st = S(0x23282a, M_METAL, .7f);
    for (float q : {-.18f, .18f}) m.cyl({q, 0, 1.72f * s}, {q, 6.7f * s, 1.72f * s}, .02f, .02f, 4, false);
    for (int i = 0; i < 16; i++) m.cyl({-.18f, i * .42f * s, 1.72f * s}, {.18f, i * .42f * s, 1.72f * s}, .014f, .014f, 4, false);
  }
  // Sign on a bracket at right angles to the wall, readable from both directions.
  void bladeSign(MB &m, float x, float y, float w, float h, vec4 uv, unsigned edge) {
    m.st = S(edge, M_METAL, .5f);
    m.bbox({x - .07f, y, .22f}, {x + .07f, y + h, .22f + w});
    m.st = S(0x24282a, M_METAL, .5f);
    for (float q : {y + .25f, y + h - .25f}) m.cyl({x, q, 0}, {x, q, .24f}, .025f, .025f, 6, false);
    m.cyl({x, y + h + .7f, .02f}, {x, y + h, .1f + w}, .01f, .01f, 4, false);
    decal(m, {x - .074f, y + .05f, .27f}, {0, 0, w - .1f}, {0, h - .1f, 0}, uv, .10f);
    decal(m, {x + .074f, y + .05f, .17f + w}, {0, 0, .1f - w}, {0, h - .1f, 0}, uv, .10f);
    m.st = S(edge, M_GLOW, .4f, .06f);
    for (float s : {-.085f, .085f})
      for (float q : {.25f, .19f + w}) m.cyl({x + s, y + .04f, q}, {x + s, y + h - .04f, q}, .012f, .012f, 5, false);
  }
  // Racks of goods: boards and front faces only. o = lower left as seen by a customer, u along the wall, n toward the customer.
  static void racks(MB &m, vec3 o, vec3 u, vec3 n, float L, float H, float iw, float step, const unsigned *pal, int np, Rng &r) {
    for (float y = 0; y + step < H + .02f; y += step) {
      m.st = S(0x7a5c40, M_PLAIN, .7f, .08f);
      vec3 a = o + vec3{0, y, 0};
      m.quad(a, a + u * L, a + u * L + n * .3f, a + n * .3f);
      m.quad(a + n * .3f - vec3{0, .03f, 0}, a + u * L + n * .3f - vec3{0, .03f, 0}, a + u * L + n * .3f, a + n * .3f);
      float x = .03f;
      while (x + iw < L) {
        float w = iw * r.r(.62f, .94f), h = step * r.r(.55f, .86f);
        if (r.chance(.93f)) {
          m.st = S(rgb(pal[r.i(np)]) * r.r(.7f, 1.05f), M_PLAIN, .5f, .12f);
          vec3 q = a + u * x + n * r.r(.18f, .28f);
          m.quad(q, q + u * w, q + u * w + vec3{0, h, 0}, q + vec3{0, h, 0});
        }
        x += iw;
      }
    }
  }
  // A shallow furnished shop behind the glass, between inner walls a and b.
  static void shopRoom(MB &m, float a, float b, int si, Rng &r, int open) {
    const Shop &s = shops()[si];
    const char kind = roomKind(si);
    const float z0 = -.35f, z1 = -3.5f, H = 2.95f, w = b - a, y = .035f;
    const vec3 X{1, 0, 0}, Z{0, 0, 1};
    vec3 wall = lerp(rgb(s.bg), rgb(0xe8dcc4), .72f);
    static const unsigned hot[] = {0xd8301f, 0xf5c518, 0x1f5fae, 0x1a7a3c, 0xe5186f, 0xf28a30, 0xf4f0e4, 0x2a2a34},
                          wine[] = {0x2a4a2a, 0x5a2a14, 0x9ab0a4, 0x4a1018, 0xb8802a}, tool[] = {0x8a8e92, 0xb8842c, 0xa83020, 0x5a4a3c, 0xd8d4c8, 0x2a4a7a};
    m.st = S(wall, M_PLAIN, .8f, .10f);
    m.quad({a, y, z1}, {b, y, z1}, {b, H, z1}, {a, H, z1});
    if (!(open & 1)) m.quad({a, y, z1}, {a, y, z0}, {a, H, z0}, {a, H, z1});
    if (!(open & 2)) m.quad({b, y, z0}, {b, y, z1}, {b, H, z1}, {b, H, z0});
    m.st = S(0xd8d4c8, M_PLAIN, .8f, .10f);
    const float lift = cornerLift(m), top = H - lift;
      m.quad({a, top, z0}, {b, top, z0}, {b, top, z1}, {a, top, z1});
    int nx = std::max(2, (int)(w / .62f));
    for (int i = 0; i < nx; i++)
      for (int j = 0; j < 6; j++) {
        m.st = S((i + j) & 1 ? 0xb8b0a0 : 0x5a4c44, M_PLAIN, .35f, .06f);
        float p = lerp(a, b, (float)i / nx), q = lerp(a, b, (i + 1.f) / nx), c = lerp(-.1f, z1, j / 6.f), d = lerp(-.1f, z1, (j + 1) / 6.f);
        m.quad({p, y + lift, c}, {q, y + lift, c}, {q, y + lift, d}, {p, y + lift, d});
      }
    int nl = std::max(1, (int)(w / 3));
    m.st = S(0xf4f8ff, M_GLOW, .5f, .30f);
    for (int i = 0; i < nl; i++) m.box({lerp(a, b, (i + .5f) / nl), H - .06f, -1.9f}, {.62f, .03f, .09f});
    Finish dark = S(0x1c1c20, M_PLAIN, .5f, .02f), trim = S(rgb(s.trim) * .85f, M_PLAIN, .45f, .10f);
    if (kind == 's') {
      const unsigned *p = si == 14 ? wine : si == 10 ? tool : hot;
      int np = si == 14 ? 5 : si == 10 ? 6 : 8;
      float iw = si == 14   ? .12f
                 : si == 1  ? .34f
                 : si == 16 ? .36f
                 : si == 22 ? .30f
                 : si == 19 ? .22f
                            : .19f,
            st = si == 1    ? .42f
                 : si == 16 ? .26f
                 : si == 22 ? .95f
                 : si == 14 ? .44f
                            : .37f;
      racks(m, {a + .1f, .3f, z1 + .02f}, X, Z, w - .2f, 2.1f, iw, st, p, np, r);
      if (!(open & 1)) racks(m, {a + .02f, .3f, z0 - .1f}, -Z, X, 2.7f, 2.1f, iw, st, p, np, r);
      if (!(open & 2)) racks(m, {b - .02f, .3f, z1 + .35f}, Z, -X, 2.7f, 2.1f, iw, st, p, np, r);
      if (w > 5) {
        float g0 = a + w * .28f, gw = w * .44f;
        m.st = trim;
        m.bbox({g0, y, -1.96f}, {g0 + gw, 1.25f, -1.86f});
        racks(m, {g0, .15f, -1.86f}, X, Z, gw, 1.1f, iw, std::min(st, .5f), p, np, r);
      }
    }
    if (kind == 'c') {
      float c1 = b - .9f;
      m.st = trim;
      m.bbox({a + .006f, y, -2.45f}, {c1, 1.02f, -1.85f});  // clear of the side wall
      m.st = S(0xd8d4c8, M_PLAIN, .3f, .10f);
      m.bbox({a + .006f, 1.02f, -2.5f}, {c1 + .04f, 1.07f, -1.8f});
      m.st = dark;
      m.box({a + w * .55f, 1.2f, -2.1f}, {.2f, .13f, .18f});
      int np = std::max(2, (int)(w / 1.25f));
      for (int i = 0; i < np; i++) {
        float c = lerp(a, b, (i + .5f) / np), hw = w / np * .44f;
        m.st = S(i & 1 ? 0x1a1a1e : s.trim, M_PLAIN, .5f, .05f);
        m.box({c, 2.25f, z1 + .04f}, {hw, .42f, .03f});
        for (int k = 0; k < 6; k++) {
          float yy = 2.55f - k * .115f, lw = hw * r.r(.8f, 1.25f);
          m.st = S(k ? 0xf4ecd8 : 0xf5c518, M_PLAIN, .5f, .25f);
          m.quad({c - hw * .85f, yy, z1 + .075f}, {c - hw * .85f + lw, yy, z1 + .075f}, {c - hw * .85f + lw, yy + (k ? .045f : .08f), z1 + .075f},
                 {c - hw * .85f, yy + (k ? .045f : .08f), z1 + .075f});
        }
      }
      racks(m, {a + .2f, .85f, z1 + .02f}, X, Z, w - .4f, .8f, .24f, .38f, hot, 8, r);
    }
    if (kind == 'b') {
      int n = std::max(2, (int)(w / 1.9f));
      for (int i = 0; i < n; i++) {
        float c = lerp(a, b, (i + .5f) / n);
        m.st = trim;
        m.box({c, 1.62f, z1 + .03f}, {.56f, .68f, .03f});
        m.st = S(0xd8e4ea, M_METAL, .06f, .05f, 1);
        m.box({c, 1.62f, z1 + .065f}, {.50f, .62f, .006f});
        m.st = trim;
        m.box({c, .86f, z1 + .2f}, {.6f, .03f, .2f});
        for (int k = 0; k < 5; k++) {
          m.st = S(hot[r.i(8)], M_PLAIN, .4f, .1f);
          m.cyl({c - .4f + k * .19f, .89f, z1 + .18f}, {c - .4f + k * .19f, 1.05f + .05f * (k & 1), z1 + .18f}, .03f, .025f, 7);
        }
        vec3 q{c, 0, -2.3f};
        m.st = S(0xb8bcc0, M_METAL, .25f, .04f, .9f);
        m.cyl(q + vec3{0, y, 0}, q + vec3{0, .06f, 0}, .28f, .26f, 14);
        m.cyl(q + vec3{0, .05f, 0}, q + vec3{0, .45f, 0}, .05f, .05f, 8);
        m.st = S(rgb(si == 12 ? 0x8a1a1a : si == 18 ? 0xd890b0 : 0x26262a), M_PLAIN, .35f, .10f);
        m.roundBox(q + vec3{0, .52f, 0}, {.28f, .07f, .27f}, .04f);
        m.roundBox(q + vec3{0, .90f, -.27f}, {.26f, .34f, .06f}, .05f);
        for (float e : {-.31f, .31f}) m.roundBox(q + vec3{e, .72f, .0f}, {.04f, .03f, .24f}, .02f);
      }
    }
    if (kind == 'w') {
      int n = (int)(w / .74f);
      float d = w / n;
      for (int i = 0; i < n; i++)
        for (int j = 0; j < 2; j++) {
          vec3 c{a + (i + .5f) * d, y + .52f + j * 1.05f, z1 + .36f};
          m.st = S(j ? 0xe4e6e2 : 0xd0d8dc, M_PLAIN, .3f, .13f);
          m.box(c, {d * .48f, .51f, .34f});
          m.st = S(0xb8bcc0, M_METAL, .25f, .05f, .9f);
          m.cyl(c + vec3{0, -.04f, .34f}, c + vec3{0, -.04f, .37f}, .24f, .22f, 16);
          m.st = dark;
          m.cyl(c + vec3{0, -.04f, .37f}, c + vec3{0, -.04f, .376f}, .17f, .17f, 16);
          if (r.chance(.5f)) {
            m.st = S(hot[r.i(8)], M_CLOTH, .9f, .08f);
            m.cyl(c + vec3{0, -.10f, .376f}, c + vec3{0, -.10f, .38f}, .10f, .10f, 9);
          }
          m.st = trim;
          m.box(c + vec3{0, .40f, .345f}, {d * .42f, .05f, .006f});
        }
      m.st = S(0xe8e2d2, M_PLAIN, .4f, .12f);
      m.box({(a + b) * .5f, .86f, -1.7f}, {w * .26f, .03f, .4f});
      m.st = dark;
      for (float e : {-.24f, .24f}) m.box({(a + b) * .5f + w * e, .43f, -1.7f}, {.03f, .41f, .3f});
      for (int i = 0; i < 4; i++) {
        m.st = S(hot[r.i(8)], M_CLOTH, .9f, .1f);
        m.roundBox({(a + b) * .5f + w * (-.18f + .12f * i), .95f, -1.7f}, {.17f, .06f, .14f}, .03f);
      }
    }
    if (kind == 'n')
      for (int j = 0; j < 2; j++) {
        float z = -1.6f - j * 1.3f;
        int n = (int)(w / 1.05f);
        m.st = trim;
        m.bbox({a + .2f, .72f, z - .35f}, {b - .2f, .76f, z + .35f});
        m.st = dark;
        m.bbox({a + .2f, y, z - .34f}, {b - .2f, .72f, z - .30f});
        for (int i = 0; i < n; i++) {
          vec3 c{lerp(a + .2f, b - .2f, (i + .5f) / n), 1.0f, z};
          m.st = S(0xc8c0a8, M_PLAIN, .5f, .10f);
          m.roundBox(c, {.22f, .20f, .20f}, .03f);
          m.box(c - vec3{0, .21f, 0}, {.12f, .03f, .12f});
          static const unsigned sc[] = {0x2a6af0, 0x40c0a0, 0x7040d0, 0xe0e8f0};
          m.st = S(sc[r.i(4)], M_GLOW, .3f, .10f);
          m.box(c + vec3{0, .01f, .20f}, {.17f, .14f, .006f});
        }
      }
  }
  void storefront(MB &m, float x0, float w, int k, float h, unsigned trim, Rng &r, bool gated,
                  int open = 0) {  // open: 1 no wall to the left of the room, 2 none to its right, where another front turns the corner
    const Shop &s = shops()[k % shops().size()];
    int si = k % (int)shops().size();
    const float bh = .55f, gt = 2.75f, sg = 3.05f, st = 3.95f;
    float dw = 1.15f;
    bool left = r.chance(.5f);
    if (si == 12) left = false;
    float dx = left ? x0 + .35f : x0 + w - .35f - dw;
    Finish pil = S(trim, M_STONE, .8f, 0, .5f), kick = S(rgb(s.trim) * .9f, M_PLAIN, .5f);
    m.st = pil;
    m.bbox({x0 + .004f, 0, -.35f}, {x0 + .3f, h, .10f}, 16);  // 4 mm short of the ends: at a corner the side lies in the next wall's plane
    m.bbox({x0 + w - .3f, 0, -.35f}, {x0 + w - .004f, h, .10f}, 16);
    m.bbox({x0 + .004f, st, -.35f}, {x0 + w - .004f, h + cornerLift(m), .12f}, 16);
    m.st = S(0x1c1f20, M_PLAIN, .5f);
    m.bbox({x0 + .3f, gt, -.3f}, {x0 + w - .3f, sg, .02f}, 16);
    float a = x0 + .3f, b = x0 + w - .3f;
    MB pane(&glass);
    pane.X = m.X;
    pane.st = S(0x6a7c78, M_PANE, .08f);
    m.st = kick;
    m.bbox({a, 0, -.25f}, {dx, bh, 0}, 16 | 2);
    m.bbox({dx + dw, 0, -.25f}, {b, bh, 0}, 16 | 1);
    m.st = S(0x101214, M_PLAIN);
    m.bbox({dx, 0, -1.1f}, {dx + dw, .03f, 0});
    auto glassSeg = [&](float p, float q) {
      if (q - p < .3f) return;
      pane.quad({p, bh, -.05f}, {q, bh, -.05f}, {q, gt, -.05f}, {p, gt, -.05f});
      int na = std::max(1, (int)((q - p) / 2.9f));
      int art = shopArt(si);
      if (q - p > 1.6f && art >= 0 && art < WIN_N)
        for (int i = 0; i < na; i++) {
          float c0 = lerp(p, q, (float)i / na) + .06f, c1 = lerp(p, q, (i + 1.f) / na) - .06f, aw = std::min(c1 - c0, 3.1f), ah = std::min(1.42f, aw * .46f),
                c = (c0 + c1 - aw) * .5f;
          decal(m, {c, bh + .05f, -.12f}, {aw, 0, 0}, {0, ah, 0}, tWin[art], .05f);
        }
      m.st = S(0xb0b4b6, M_METAL, .35f, 0, .85f);
      int n = std::max(1, (int)((q - p) / 1.8f));
      for (int i = 0; i <= n; i++) {
        float c = lerp(p, q, (float)i / n);
        m.bbox({c - .03f, bh, -.1f}, {c + .03f, gt, -.02f}, 28);
      }
      m.bbox({p, bh - .02f, -.1f}, {q, bh + .05f, 0}, 20);
    };
    if (gated) {
      decal(m, {a, 0, .02f}, {b - a, 0, 0}, {0, gt, 0}, tGate);
      gateTags(m, a, 0, b - a, gt, .03f, si);
      m.st.param = 1;
      m.st = S(0x6a6e70, M_METAL, .5f, 0, .5f);
      for (float q : {a, b - .08f}) m.bbox({q, 0, 0}, {q + .08f, gt, .06f}, 16);
      m.bbox({a, gt - .06f, 0}, {b, gt + .24f, .22f}, 16);
    } else {
      glassSeg(a, dx);
      glassSeg(dx + dw, b);
      pane.quad({dx + .1f, .12f, -.68f}, {dx + dw - .1f, .12f, -.68f}, {dx + dw - .1f, gt, -.68f}, {dx + .1f, gt, -.68f});
      shopRoom(m, a, b, si, r, open);
      m.st = S(s.trim, M_METAL, .5f, 0, .1f);
      m.bbox({dx, 0, -.75f}, {dx + .1f, gt, -.65f});
      m.bbox({dx + dw - .1f, 0, -.75f}, {dx + dw, gt, -.65f});
      m.bbox({dx, .0f, -.75f}, {dx + dw, .12f, -.65f});
      m.st = S(0xc8ccd0, M_METAL, .3f, 0, .9f);
      m.bbox({dx + dw - .22f, .9f, -.63f}, {dx + dw - .18f, 1.4f, -.58f});
      m.st = pil;
      m.quad({dx, 0, 0}, {dx, 0, -.7f}, {dx, gt, -.7f}, {dx, gt, 0});
      m.quad({dx + dw, 0, -.7f}, {dx + dw, 0, 0}, {dx + dw, gt, 0}, {dx + dw, gt, -.7f});
      // Their other sides too: the shop window looks into the room, past the side of the doorway.
      m.quadFacing({dx - .006f, 0, 0}, {dx - .006f, 0, -.7f}, {dx - .006f, gt, -.7f}, {dx - .006f, gt, 0}, {-1, 0, 0});
      m.quadFacing({dx + dw + .006f, 0, -.7f}, {dx + dw + .006f, 0, 0}, {dx + dw + .006f, gt, 0}, {dx + dw + .006f, gt, -.7f}, {1, 0, 0});
      m.quad({dx, gt, -.75f}, {dx + dw, gt, -.75f}, {dx + dw, gt, -.3f}, {dx, gt, -.3f});
      for (int i = 0; i < 2; i++) decal(m, {dx + .18f + i * .30f, 1.55f - i * .12f, -.69f}, {.24f, 0, 0}, {0, .33f, 0}, tPosters[r.i(12)]);
      float nx = dx > x0 + w * .5f ? a + .35f : dx + dw + .35f;
      decal(m, {nx, 2.12f, -.075f}, {1.35f, 0, 0}, {0, .52f, 0}, tNeon[si], .30f);
      if (r.chance(.8f)) decal(m, {dx > x0 + w * .5f ? dx - .62f : b - .62f, 1.95f, -.07f}, {.5f, 0, 0}, {0, .70f, 0}, tPosters[r.i(12)]);
    }
    m.st = S(s.trim, M_METAL, .5f, 0, .1f);
    m.bbox({x0 + .15f, sg, -.1f}, {x0 + w - .15f, st, .16f}, 16);
    m.st = S({.80f, .80f, .80f}, M_SIGN, .5f, .05f, 1);
    m.quadUV({x0 + .2f, sg + .04f, .165f}, {x0 + w - .2f, sg + .04f, .165f}, {x0 + w - .2f, st - .04f, .165f}, {x0 + .2f, st - .04f, .165f}, tShop[si]);
    m.st = S(0x24282a, M_METAL, .5f);
    for (float q : {.25f, .5f, .75f}) {
      float c = x0 + w * q;
      m.cyl({c, st + .15f, .1f}, {c, st + .22f, .55f}, .015f, .015f, 5, false);
      m.st = S(0xffd9a0, M_GLOW, .5f, .16f);
      m.box({c, st + .17f, .56f}, {.07f, .02f, .07f});
      m.st = S(0x24282a, M_METAL, .5f);
      m.cyl({c, st + .19f, .56f}, {c, st + .3f, .52f}, .12f, .04f, 10);
    }
    if (s.awning) {
      int n = std::max(6, (int)(w / .4f));
      auto col = [&](int i) { return awningCloth(s.awning == 1 ? (i & 1 ? s.bg : 0xd2ccbc) : s.trim, i, si); };
      for (int i = 0; i < n; i++) {
        float p = lerp(a, b, (float)i / n), q = lerp(a, b, (float)(i + 1) / n);
        m.st = col(i);
        m.quad({p, 2.55f, 1.25f}, {q, 2.55f, 1.25f}, {q, 3.02f, .12f}, {p, 3.02f, .12f});
        float c = (p + q) * .5f;
        m.quad({p, 2.38f, 1.255f}, {q, 2.38f, 1.255f}, {q, 2.55f, 1.25f}, {p, 2.55f, 1.25f});
        uint32_t t = m.vert({p, 2.38f, 1.255f}, {0, 0, 1}, {0, 0});
        m.vert({c, 2.30f, 1.257f}, {0, 0, 1}, {0, 0});
        m.vert({q, 2.38f, 1.255f}, {0, 0, 1}, {0, 0});
        m.tri(t, t + 1, t + 2);
        m.out->v[t - 4].c[3] = m.out->v[t - 3].c[3] = m.out->v[t].c[3] = m.out->v[t + 2].c[3] = 220;
        m.out->v[t + 1].c[3] = 191;
      }
      for (float c : {a, b}) {
        m.st = col(c == a ? 0 : n - 1);
        uint32_t t = m.vert({c, 2.40f, 1.25f}, {c == a ? -1.f : 1.f, 0, 0}, {0, 0});
        m.vert({c, 2.55f, 1.25f}, {c == a ? -1.f : 1.f, 0, 0}, {0, 0});
        m.vert({c, 3.02f, .12f}, {c == a ? -1.f : 1.f, 0, 0}, {0, 0});
        m.tri(t, t + 1, t + 2);
      }
      m.st = S(0x55595c, M_METAL, .4f, 0, .7f);
      for (float c : {a + .1f, b - .1f}) m.cyl({c, 2.54f, 1.24f}, {c, 2.9f, .05f}, .015f, .015f, 5, false);
    }
    if (si == 12)
      for (float c : {x0 + .15f}) {
        m.st = S(0xc8ccd0, M_METAL, .3f, 0, .9f);
        m.cyl({c, 1.55f, .24f}, {c, 1.62f, .24f}, .11f, .11f, 14);
        m.cyl({c, 2.42f, .24f}, {c, 2.52f, .24f}, .11f, .06f, 14);
        m.bbox({c - .03f, 1.6f, .08f}, {c + .03f, 2.45f, .16f});
        for (int i = 0; i < 36; i++)
          for (int j = 0; j < 3; j++) {
            static const unsigned bc[] = {0xf4f0e4, 0xc21d1d, 0x1f3f9a};
            m.st = S(bc[j], M_CARPAINT, .3f);
            float y0 = 1.62f + i * .0222f, t0 = i * .35f + j * TAU / 3, dt = TAU / 9;
            for (int q = 0; q < 3; q++) {
              float A = t0 + q * dt, B = A + dt;
              m.quad({c + sinf(A) * .085f, y0, .24f + cosf(A) * .085f}, {c + sinf(B) * .085f, y0, .24f + cosf(B) * .085f},
                     {c + sinf(B) * .085f, y0 + .0222f, .24f + cosf(B) * .085f}, {c + sinf(A) * .085f, y0 + .0222f, .24f + cosf(A) * .085f});
            }
          }
      }
  }
  // Residential ground floor: a door up five stone steps between cheek walls that work as hubbas.
  void stoop(MB &m, vec3 o, float x0, float w, float h, const BStyle &b, Rng &r) {
    const float cx = x0 + w * .42f, rise = .18f, tread = .28f, dw = .6f, top = 5 * rise;
    m.st = S(b.wall, b.mat, .9f, 0, .5f);
    m.quad({x0, 0, 0}, {cx - dw, 0, 0}, {cx - dw, h, 0}, {x0, h, 0});
    m.quad({cx - dw, top + 2.45f, 0}, {cx + dw, top + 2.45f, 0}, {cx + dw, h, 0}, {cx - dw, h, 0});
    float wx = cx + dw, we = x0 + w;
    m.quad({wx, 0, 0}, {we, 0, 0}, {we, 1.5f, 0}, {wx, 1.5f, 0});
    m.quad({wx, 3.45f, 0}, {we, 3.45f, 0}, {we, h, 0}, {wx, h, 0});
    m.quad({wx, 1.5f, 0}, {wx + .8f, 1.5f, 0}, {wx + .8f, 3.45f, 0}, {wx, 3.45f, 0});
    m.quad({wx + 1.95f, 1.5f, 0}, {we, 1.5f, 0}, {we, 3.45f, 0}, {wx + 1.95f, 3.45f, 0});
    windowAt(m, wx + .8f, 1.5f, 1.15f, 1.95f, 0, b.trim, 2, 0, r, 5);
    m.st = S(0x1d2322, M_METAL, .6f);
    for (int i = 0; i < 7; i++) m.cyl({wx + .85f + i * .175f, 1.5f, .03f}, {wx + .85f + i * .175f, 3.3f, .03f}, .011f, .011f, 5, false);
    for (float y : {1.8f, 2.4f, 3.0f}) m.bbox({wx + .78f, y, .02f}, {wx + 1.97f, y + .02f, .04f});
    Finish st = S(0x78594c, M_STONE, .8f, 0, 1), cap = S(0x8a6a5c, M_STONE, .6f, 0, 1);
    m.st = S(b.trim, M_STONE, .8f, 0, 1);
    for (float q : {cx - dw - .24f, cx + dw}) m.bbox({q, top, 0}, {q + .24f, top + 2.5f, .14f}, 16);
    m.bbox({cx - dw - .34f, top + 2.5f, 0}, {cx + dw + .34f, top + 2.85f, .30f}, 16);
    m.quad({cx - dw, top, 0}, {cx - dw, top, -.35f}, {cx - dw, top + 2.45f, -.35f}, {cx - dw, top + 2.45f, 0});
    m.quad({cx + dw, top, -.35f}, {cx + dw, top, 0}, {cx + dw, top + 2.45f, 0}, {cx + dw, top + 2.45f, -.35f});
    m.st = S(0x1c120c, M_PLAIN, .7f);  // the recess is closed behind and above the transom, or one sees through the house
    m.quad({cx - dw, top + 2.0f, -.40f}, {cx + dw, top + 2.0f, -.40f}, {cx + dw, top + 2.45f, -.40f}, {cx - dw, top + 2.45f, -.40f});
    m.quadFacing({cx - dw, top + 2.45f, 0}, {cx + dw, top + 2.45f, 0}, {cx + dw, top + 2.45f, -.40f}, {cx - dw, top + 2.45f, -.40f}, {0, -1, 0});
    m.st = S(0x3a2016, M_CARPAINT, .35f);
    m.bbox({cx - dw, top, -.40f}, {cx + dw, top + 2.05f, -.34f});
    m.st = S(0x2c1810, M_CARPAINT, .35f);
    for (float q : {-.30f, .30f})
      for (float y : {.25f, 1.1f}) m.bbox({cx + q - .19f, top + y, -.34f}, {cx + q + .19f, top + y + (y > 1 ? .8f : .65f), -.325f});
    m.st = S(0xffd9a0, M_GLOW, .5f, .10f);
    m.bbox({cx - dw, top + 2.12f, -.38f}, {cx + dw, top + 2.42f, -.36f});
    m.ball({cx - dw - .12f, top + 2.05f, .24f}, {.08f, .11f, .08f}, 10, 6);
    m.st = S(0xc8a040, M_METAL, .3f, 0, .9f);
    m.ball({cx + .47f, top + 1.0f, -.30f}, {.035f, .035f, .035f}, 8, 5);
    m.bbox({cx - .12f, top + 1.0f, -.34f}, {cx + .12f, top + 1.06f, -.325f});
    float land = .34f;
    vec3 R_{m.X.m[0], 0, m.X.m[2]}, N_{m.X.m[8], 0, m.X.m[10]};
    float yaw = atan2f(-N_.z, -N_.x);
    auto wp = [&](float x, float z) { return vec3{o.x, 0, o.z} + R_ * x + N_ * z; };
    for (int i = 0; i < 5; i++) {
      float z1 = land + (4 - i) * tread, y1 = (i + 1) * rise;
      m.st = st;
      m.bbox({cx - dw - .12f, 0, 0}, {cx + dw + .12f, y1, z1}, 16 | 3 | 4);
      m.st = cap;
      m.bbox({cx - dw - .12f, y1 - .035f, z1 - .3f}, {cx + dw + .12f, y1 + .006f, z1 + .02f}, 16);
      vec3 c = wp(cx, z1 * .5f);
      solid(SOL_BOX, c, {z1 * .5f, 0, dw + .12f}, yaw, 0, o.y + y1, o.y + y1, SF_CONCRETE, true);
    }
    float zf = land + 4 * tread + .10f, L = zf * .5f;
    for (float q : {-1.f, 1.f}) {
      float x = cx + q * (dw + .26f), ya = .40f, yb = top + .42f, hw = .14f;
      m.st = st;
      for (float s : {-1.f, 1.f}) m.quadFacing({x + s * hw, 0, 0}, {x + s * hw, 0, zf}, {x + s * hw, ya, zf}, {x + s * hw, yb, 0}, {s, 0, 0});
      m.quad({x - hw, 0, zf}, {x + hw, 0, zf}, {x + hw, ya, zf}, {x - hw, ya, zf});
      m.st = cap;
      m.quad({x - hw - .03f, ya + .01f, zf + .02f}, {x + hw + .03f, ya + .01f, zf + .02f}, {x + hw + .03f, yb + .01f, 0}, {x - hw - .03f, yb + .01f, 0});
      solid(SOL_WEDGE, wp(x, L), {L, 0, hw}, yaw, 0, o.y + ya, o.y + yb, SF_CONCRETE, true);
      for (float s : {-1.f, 1.f}) {
        vec3 a = wp(x + s * hw, 0), b2 = wp(x + s * hw, zf);
        rail({{a.x, o.y + yb + .01f, a.z}, {b2.x, o.y + ya + .01f, b2.z}}, SF_CONCRETE, "Stoop Ledge");
      }
    }
    // cellar rail and 3 garbage cans (destructible prop)
    prop(PR_STOOP_RAIL, wp(wx + 1.725f, .45f), atan2f(R_.z, R_.x));
  }
  // One mid-block building. o = bottom-left corner of the facade as seen from the street. A shop index of -1 is a stoop.
  // skip: side walls left open for a detailed party wall, 1 = local x 0, 2 = local x w.
  void building(vec3 o, vec3 r, vec3 n, float w, BStyle b, std::vector<int> shopIdx, int seed, float depth = 16, int skip = 0) {
    Rng rg(seed);
    MB m = facade(o, r, n);
    const float G = 4.3f, F = 3.3f;
    float H = G + b.floors * F;
    Finish wall = S(b.wall, b.mat, .9f, 0, .5f);
    int nb = std::max(2, (int)roundf(w / b.bay));
    float bw = w / nb;
    float sx = 0;
    for (size_t i = 0; i < shopIdx.size(); i++) {
      float sw = w / shopIdx.size();
      if (shopIdx[i] < 0)
        stoop(m, o, sx, sw, G, b, rg);
      else
        storefront(m, sx, sw, shopIdx[i], G, b.trim, rg, shopIdx[i] == 16 || shopIdx[i] == 17);
      sx += sw;
    }
    if (shopIdx.empty()) {
      m.st = wall;
      m.quad({0, 0, 0}, {w, 0, 0}, {w, G, 0}, {0, G, 0});
    }
    float ww = b.kind == 3   ? bw * .74f
               : b.kind == 1 ? bw * .72f
                             : std::min(1.25f, bw * .5f),
          wh = b.kind == 3   ? 2.3f
               : b.kind == 1 ? 2.4f
                             : 1.85f,
          sill = b.kind == 3   ? .6f
                 : b.kind == 1 ? .5f
                               : .8f;
    for (int f = 0; f < b.floors; f++) {
      float y = G + f * F;
      m.st = wall;
      std::vector<Op> ops;
      for (int i = 0; i < nb; i++) ops.push_back({i * bw + (bw - ww) * .5f, ww, 0});
      band(m, 0, w, y, F, sill, wh, ops, b.trim, b.kind, rg, seed + f * 13);
      if (b.kind == 1) {
        m.st = S(b.trim, M_PLAIN, .6f);
        for (int i = 0; i <= nb; i++) {
          float x = clampf(i * bw, .16f, w - .16f);
          m.cyl({x, y + .35f, .05f}, {x, y + F - .5f, .05f}, .13f, .11f, 12, false);
          m.bbox({x - .18f, y + .2f, 0}, {x + .18f, y + .38f, .24f}, 16);
          m.bbox({x - .18f, y + F - .5f, 0}, {x + .18f, y + F - .32f, .24f}, 16);
        }
        m.bbox({0, y - .1f, 0}, {w, y + .16f, .30f}, 16);
      }
      if (b.kind == 2 && f % 2 == 0) {
        m.st = S(b.trim, M_STONE, .8f, 0, 1);
        m.bbox({0, y - .06f, 0}, {w, y + .12f, .12f}, 16);
      }
    }
    // cornice, parapet, sides, roof
    m.st = S(b.kind == 3 ? b.wall : b.trim, b.kind == 3 ? b.mat : M_PLAIN, .7f);
    if (b.kind != 3) {
      m.bbox({-.05f, H - .15f, 0}, {w + .05f, H + .15f, .25f});
      m.bbox({-.1f, H + .15f, -.1f}, {w + .1f, H + .42f, .55f});
      m.bbox({-.12f, H + .42f, -.1f}, {w + .12f, H + .52f, .68f});
      int nd = (int)(w / .55f);
      for (int i = 0; i <= nd; i++) {
        float x = lerp(.1f, w - .1f, (float)i / nd);
        m.bbox({x - .07f, H - .12f, 0}, {x + .07f, H + .16f, .46f}, 24);
      }
    }
    m.st = wall;
    m.quad({0, H, 0}, {w, H, 0}, {w, H + .9f, 0}, {0, H + .9f, 0});
    m.quad({w, H, -.3f}, {0, H, -.3f}, {0, H + .9f, -.3f}, {w, H + .9f, -.3f});
    m.st = S(b.trim, M_STONE, .8f, 0, 1);
    m.bbox({0, H + .9f, -.34f}, {w, H + 1.0f, .04f});
    m.st = S(rgb(b.wall) * .86f, M_BRICK, .9f);
    if (!(skip & 2)) m.quad({w, 0, 0}, {w, 0, -depth}, {w, H + .6f, -depth}, {w, H + .6f, 0});
    if (!(skip & 1)) m.quad({0, 0, -depth}, {0, 0, 0}, {0, H + .6f, 0}, {0, H + .6f, -depth});
    m.quad({w, 0, -depth}, {0, 0, -depth}, {0, H, -depth}, {w, H, -depth});
    m.st = S(0x3c3a38, M_ROOF);
    m.quad({0, H, 0}, {w, H, 0}, {w, H, -depth}, {0, H, -depth});
    for (int i = 0; i < 3; i++) {
      m.st = S(0x8c8f90, M_METAL, .6f, 0, .3f);
      float x = rg.r(1, w - 1), z = -rg.r(2, depth - 2), q = rg.r(.4f, .9f);
      m.bbox({x - q, H, z - q}, {x + q, H + rg.r(.7f, 1.5f), z + q});
    }
    m.st = S(0x5a2c22, M_BRICK, .9f);
    float cx = rg.r(1.5f, w - 1.5f);
    m.bbox({cx - .4f, H, -depth * .6f}, {cx + .4f, H + 2.2f, -depth * .6f + .8f});
    m.st = S(0x44484a, M_METAL);
    float ax = rg.r(1, w - 1);
    m.cyl({ax, H, -2}, {ax, H + 3.2f, -2}, .02f, .015f, 5, false);
    for (int i = 0; i < 4; i++) m.cyl({ax - .5f + i * .05f, H + 3.1f - i * .25f, -2}, {ax + .5f - i * .05f, H + 3.1f - i * .25f, -2}, .01f, .01f, 4, false);
    if (rg.chance(.7f)) dish(m, {rg.r(1, w - 1), H + 1.0f, -.15f}, .42f, rg.r(-.5f, .5f));
    if (b.escape) {
      float ew = std::min(w * .5f, bw * 2.f - .3f);
      fireEscape(m, bw * (nb / 2) - ew * .5f, ew, G, b.floors, F, seed);
    }
    if (b.tower) waterTower(o + r * (w * .5f) - n * (depth * .5f) + vec3{0, H, 0}, 1.f);
    vec3 c = o + r * (w * .5f) - n * (depth * .5f);
    solid(SOL_BOX, c, fabsf(r.x) > .5f ? vec3{w * .5f, 0, depth * .5f} : vec3{depth * .5f, 0, w * .5f}, 0, 0, H + 1, H + 1, SF_BRICK);
  }
  // The long flank of a corner building: lot-line windows, some bricked up or boarded, pipes, parapet. rows[f] holds one letter per bay:
  // w window, b bricked, p plywood, g glass block, space = plain wall.
  void partyWall(MB &m, float w, unsigned col, const std::vector<const char *> &rows, int seed) {
    const float G = 4.3f, F = 3.3f, H = G + rows.size() * F;
    Rng r(seed);
    Finish wall = S(col, M_BRICK, .9f, 0, .5f);
    m.st = wall;
    m.quad({0, 0, 0}, {w, 0, 0}, {w, G, 0}, {0, G, 0});
    for (size_t f = 0; f < rows.size(); f++) {
      std::vector<Op> ops;
      int n = (int)strlen(rows[f]);
      float bw = w / n;
      for (int i = 0; i < n; i++)
        if (rows[f][i] != ' ') {
          char c = rows[f][i];
          ops.push_back({i * bw + bw * .5f - .52f, 1.04f, c == 'w' ? 0 : c == 'b' ? 1 : c == 'p' ? 2 : 3});
        }
      m.st = wall;
      band(m, 0, w, G + f * F, F, .85f, 1.7f, ops, 0xa89c88, 0, r, seed + (int)f * 7);
    }
    m.st = wall;
    m.quad({0, H, 0}, {w, H, 0}, {w, H + .9f, 0}, {0, H + .9f, 0});
    m.quad({w, H, -.3f}, {0, H, -.3f}, {0, H + .9f, -.3f}, {w, H + .9f, -.3f});
    m.st = S(0xa89c88, M_STONE, .8f, 0, 1);
    m.bbox({0, H + .9f, -.34f}, {w, H + 1.0f, .05f});
    m.st = S(0x2a2c2c, M_METAL, .7f);
    for (float x = 2.5f; x < w; x += 6.2f) {
      m.cyl({x, G - .1f, .0f}, {x, G - .1f, .04f}, .16f, .16f, 8);
      m.cyl({x, G + F - .15f, .0f}, {x, G + F - .15f, .04f}, .16f, .16f, 8);
    }
  }
  // Back-of-house fittings for a blank ground floor. y0 = floor level in the facade frame.
  void steelDoor(MB &m, float x, float y0) {
    m.st = S(0x2c3236, M_METAL, .5f);
    m.bbox({x - .08f, y0, 0}, {x + 1.08f, y0 + 2.2f, .07f}, 16);
    decal(m, {x, y0 + .02f, .075f}, {1.0f, 0, 0}, {0, 2.1f, 0}, tSteel);
    m.st = S(0x2c3236, M_METAL, .5f);
    m.cyl({x + .5f, y0 + 2.55f, 0}, {x + .5f, y0 + 2.6f, .22f}, .02f, .02f, 5, false);
    m.cyl({x + .5f, y0 + 2.56f, .22f}, {x + .5f, y0 + 2.68f, .20f}, .14f, .05f, 10);
    m.st = S(0xffcf8a, M_GLOW, .5f, .4f);
    m.ball({x + .5f, y0 + 2.55f, .22f}, {.06f, .05f, .06f}, 8, 5);
  }
  void rollGate(MB &m, float x, float y0, float w, float h, vec4 uv, int tag = -1) {
    decal(m, {x, y0, .05f}, {w, 0, 0}, {0, h, 0}, uv);
    if (tag >= 0) gateTags(m, x, y0, w, h, .06f, tag);
    m.st = S(0x565b5e, M_METAL, .5f, 0, .3f);
    m.bbox({x - .086f, y0, 0}, {x, y0 + h, .10f}, 16);
    m.bbox({x + w, y0, 0}, {x + w + .086f, y0 + h, .10f}, 16);
    m.bbox({x - .086f, y0 + h, 0}, {x + w + .086f, y0 + h + .36f, .34f}, 16);
  }
  void barWindow(MB &m, float x, float y, float w, float h, int k) {
    m.st = S(0xa89c88, M_STONE, .8f, 0, 1);
    m.bbox({x - .1f, y - .1f, 0}, {x + w + .1f, y, .09f}, 16);
    m.bbox({x - .1f, y + h, 0}, {x + w + .1f, y + h + .16f, .06f}, 16);
    m.st = S(0xffffff, M_WINDOW, .1f);
    float u = k * 3.1f + 1;
    m.quadUV({x, y, .012f}, {x + w, y, .012f}, {x + w, y + h, .012f}, {x, y + h, .012f}, {u, .8f, u + w, .8f + h});
    m.st = S(0x1d2322, M_METAL, .6f);
    int n = (int)(w / .14f);
    for (int i = 0; i <= n; i++) m.bbox({x + w * i / n - .008f, y, .05f}, {x + w * i / n + .008f, y + h, .066f}, 28);
    for (float q : {.2f, .8f}) m.bbox({x - .04f, y + h * q, .045f}, {x + w + .04f, y + h * q + .025f, .07f}, 16);
  }
  void meters(MB &m, float x, float y) {
    for (int i = 0; i < 4; i++) {
      m.st = S(0x9a9fa2, M_METAL, .5f, 0, .5f);
      m.bbox({x + i * .34f, y, 0}, {x + i * .34f + .26f, y + .42f, .12f}, 16);
      m.st = S(0xb8c4c4, M_METAL, .2f, 0, .7f);
      m.cyl({x + i * .34f + .13f, y + .24f, .12f}, {x + i * .34f + .13f, y + .24f, .18f}, .085f, .08f, 12);
      m.st = S(0x6a6e70, M_METAL, .5f, 0, .4f);
      m.cyl({x + i * .34f + .13f, y + .42f, .06f}, {x + i * .34f + .13f, y + 1.2f, .06f}, .02f, .02f, 5, false);
    }
    m.bbox({x - .05f, y + 1.18f, 0}, {x + 1.35f, y + 1.32f, .12f}, 16);
    m.cyl({x + 1.1f, y + 1.3f, .06f}, {x + 1.1f, y + 5.2f, .06f}, .03f, .03f, 6, false);
  }
  void billboard(vec3 c, float w, float h, float yaw, int ad, float leg = 2.f) {  // rooftop billboard facing local +z; c is on the roof
    MB m = mb();
    m.X = mAt(c, yaw);
    m.st = S(0x2b3032, M_METAL, .6f);
    for (int i = 0; i < 4; i++) {
      float x = lerp(-w * .45f, w * .45f, i / 3.f);
      m.cyl({x, 0, -.2f}, {x, leg + .2f + h, -.2f}, .08f, .08f, 6, false);
      m.cyl({x, 0, -2.4f}, {x, leg + h * .7f, -.2f}, .05f, .05f, 5, false);
      if (i < 3) {
        float x2 = lerp(-w * .45f, w * .45f, (i + 1) / 3.f);
        m.cyl({x, .2f, -.2f}, {x2, leg, -.2f}, .04f, .04f, 5, false);
        m.cyl({x2, .2f, -.2f}, {x, leg, -.2f}, .04f, .04f, 5, false);
      }
    }
    m.box({0, leg + h * .5f, -.08f}, {w * .5f + .12f, h * .5f + .12f, .07f});
    m.box({0, leg - .15f, .4f}, {w * .5f, .03f, .35f});
    float lt = fabsf(yaw) < 1 ? .72f : 1;
    sign(xform(m.X, {-w * .5f, leg, 0}), xdir(m.X, {w, 0, 0}), {0, h, 0}, tAds[ad & 7], .06f, {lt, lt, lt});
    for (int i = 0; i < 4; i++) {
      float x = lerp(-w * .4f, w * .4f, i / 3.f);
      m.st = S(0x2b3032, M_METAL);
      m.cyl({x, leg - .15f, .1f}, {x, leg - .3f, 1.0f}, .02f, .02f, 5, false);
      m.st = S(0xffe2b0, M_GLOW, .5f, .2f);
      m.box({x, leg - .25f, 1.05f}, {.16f, .04f, .06f});
    }
  }
  void scaffold(float x0, float x1, float z0, float z1) {  // sidewalk shed
    MB m = mb();
    m.st = S(0x9aa0a0, M_METAL, .5f, 0, .7f);
    float y = CURB;
    int n = (int)((x1 - x0) / 2.8f);
    for (int i = 0; i <= n; i++)
      for (float z : {z0, z1}) {
        float x = lerp(x0, x1, (float)i / n);
        m.cyl({x, y, z}, {x, 3.4f, z}, .045f, .045f, 8, false);
        m.bbox({x - .12f, y, z - .12f}, {x + .12f, y + .05f, z + .12f});
        solid(SOL_CYL, {x, 0, z}, {.07f, 0, .07f}, 0, 0, 3.4f, 3.4f, SF_METAL, true);
      }
    for (float z : {z0, z1})
      for (int i = 0; i < n; i++) {
        float a = lerp(x0, x1, (float)i / n), b = lerp(x0, x1, (float)(i + 1) / n);
        m.cyl({a, 2.2f, z}, {b, 3.3f, z}, .022f, .022f, 5, false);
        m.cyl({b, 2.2f, z}, {a, 3.3f, z}, .022f, .022f, 5, false);
      }
    m.st = S(0x6a4c2e, M_WOOD, .9f);
    m.bbox({x0 - .2f, 3.4f, z0 - .2f}, {x1 + .2f, 3.55f, z1 + .2f});
    solidBox({x0 - .2f, 3.4f, z0 - .2f}, {x1 + .2f, 3.55f, z1 + .2f}, SF_WOOD);
    m.st = S(0x2f6a4a, M_PLY, .8f);
    m.bbox({x0 - .2f, 3.55f, z1 + .14f}, {x1 + .2f, 4.6f, z1 + .2f});
    for (float x : {x0 - .2f, x1 + .14f}) m.bbox({x, 3.55f, z0}, {x + .06f, 4.6f, z1 + .2f});
    for (int i = 0; i < 6; i++) {
      float x = x0 + .4f + i * (x1 - x0 - 2) / 5.f;
      sign({x, 3.68f, z1 + .21f}, {i % 2 ? .62f : 1.6f, 0, 0}, {0, .8f, 0}, i % 2 ? tPosters[i + 3] : tTags[i]);
      if (i % 2)
        for (int k = 1; k < 3; k++) sign({x + .66f * k, 3.68f, z1 + .21f}, {.62f, 0, 0}, {0, .8f, 0}, tPosters[i + 3]);
    }
    m.st = S(0xffe2b0, M_GLOW, .5f, .4f);
    for (int i = 0; i < n; i++) m.box({lerp(x0, x1, (i + .5f) / n), 3.34f, (z0 + z1) * .5f}, {.3f, .03f, .05f});
    m.st = S(0x24282a, M_METAL, .6f);
    std::vector<vec3> w;
    for (int i = 0; i <= 10; i++) w.push_back({lerp(x0, x1, i / 10.f), 3.30f - (i & 1) * .06f, (z0 + z1) * .5f + .1f});
    for (int i = 0; i < 10; i++) m.cyl(w[i], w[i + 1], .008f, .008f, 4, false);
  }
  // ---- the layout ----
  void line(float x0, float z0, float x1, float z1, float w, unsigned c, float y = .004f) {
    MB m = mb();
    m.st = S(c, M_PAINT, .7f);
    vec3 a{x0, y, z0}, b{x1, y, z1}, d = norm(b - a), n{-d.z * w * .5f, 0, d.x * w * .5f};
    m.quad(a + n, b + n, b - n, a - n);
  }
  void put(int kind, float x, float z, float yaw = 0, float y = CURB) { prop(kind, {x, y, z}, yaw); }
  void ground_() {
    MB m = mb();
    Finish sw = S(0xb4aca0, M_SIDEWALK, .9f), cb = S(0xa09a92, M_STONE, .8f, 0, 1);
    auto walk = [&](vec3 a, vec3 b, bool col = true) {
      m.st = sw;
      m.quad({a.x, CURB, b.z}, {b.x, CURB, b.z}, {b.x, CURB, a.z}, {a.x, CURB, a.z});
      m.st = cb;
      m.quad({a.x, 0, b.z}, {b.x, 0, b.z}, {b.x, CURB, b.z}, {a.x, CURB, b.z});
      m.quad({b.x, 0, a.z}, {a.x, 0, a.z}, {a.x, CURB, a.z}, {b.x, CURB, a.z});
      m.quad({b.x, 0, b.z}, {b.x, 0, a.z}, {b.x, CURB, a.z}, {b.x, CURB, b.z});
      m.quad({a.x, 0, a.z}, {a.x, 0, b.z}, {a.x, CURB, b.z}, {a.x, CURB, a.z});
      if (col) solidBox({a.x, 0, a.z}, {b.x, CURB, b.z}, SF_CONCRETE);
    };
    walk({-80, 0, -70}, {80, 0, -6});
    walk({-80, 0, 6}, {-52, 0, 70}, false);
    walk({-46.5f, 0, 6}, {-44, 0, 70}, false);
    walk({-52, 0, 6}, {-46.5f, 0, 7}, false);
    walk({-52, 0, 8.6f}, {-46.5f, 0, 70}, false);
    solidBox({-80, 0, 6}, {-44, CURB, 70}, SF_CONCRETE);
    walk({44, 0, 6}, {80, 0, 70});
    walk({-44, 0, 6}, {44, 0, 11});
    walk({-44, 0, 45}, {44, 0, 70});
    m.st = S(0x8a8078, M_PAVER, .85f);
    m.quad({-44, CURB, 45}, {0, CURB, 45}, {0, CURB, 11}, {-44, CURB, 11});
    m.st = S(0x3a3a3c, M_ASPHALT);
    m.quad({0, CURB, 45}, {44, CURB, 45}, {44, CURB, 11}, {0, CURB, 11});
    solidBox({-44, 0, 11}, {44, CURB, 46}, SF_CONCRETE);
    for (float x = -72; x < 72; x += 5) line(x, 0, x + 2.6f, 0, .13f, 0xe8b52a);
    for (float z : {-3.95f, 3.95f})
      for (float x = -70; x < 70; x += 6.2f) line(x, z - .5f, x, z + .5f, .09f, 0xe8e6de);
    float y = CURB + .004f;
    line(3, 13, 41, 13, .06f, 0xe8e6de, y);
    line(3, 36, 41, 36, .06f, 0xe8e6de, y);
    line(3, 13, 3, 36, .06f, 0xe8e6de, y);
    line(41, 13, 41, 36, .06f, 0xe8e6de, y);
    line(22, 13, 22, 36, .06f, 0xe8b52a, y);
    for (int i = 0; i < 28; i++) {
      float a = TAU * i / 28, b = TAU * (i + 1) / 28;
      line(22 + cosf(a) * 3.6f, 25 + sinf(a) * 3.6f, 22 + cosf(b) * 3.6f, 25 + sinf(b) * 3.6f, .07f, 0xe8b52a, y);
    }
  }
  void plaza() {
    const float T = CURB + 7 * .18f;
    Finish brick = S(0x8a3f2c, M_BRICK, .9f), stone = S(0x9d978e, M_STONE, .8f, 0, .6f), cap = S(0xb9b3a8, M_STONE, .55f, 0, 1);
    MB m = mb();
    // upper terrace with brick face
    auto deck = [&](float x0, float x1, float z0, float z1) {
      m.st = brick;
      m.quad({x0, 0, z0 + 0.f}, {x0, 0, z0}, {x0, T, z0}, {x0, T, z0});
      m.quad({x1, CURB, z0}, {x0, CURB, z0}, {x0, T, z0}, {x1, T, z0});
      m.st = S(0x7d7a74, M_PAVER, .85f);
      m.quad({x0, T, z1}, {x1, T, z1}, {x1, T, z0}, {x0, T, z0});
    };
    deck(-44, -6, 31, 45);
    m.st = brick;
    m.quad({-6, CURB, 45}, {-6, CURB, 31}, {-6, T, 31}, {-6, T, 45});
    solidBox({-44, 0, 31}, {-6, T, 46}, SF_CONCRETE);
    m.st = cap;
    for (auto e : {vec2{-44, -40.6f}, vec2{-31.4f, -27}, vec2{-10, -6}}) m.bbox({e.x, T - .1f, 30.92f}, {e.y, T + .012f, 31.35f});
    // seven stairs, hubba ledges, handrail
    for (int i = 0; i < 7; i++) {
      float z1 = 31 - i * .34f, h = T - (i + 1) * .18f;
      if (i < 6) {
        m.st = stone;
        m.bbox({-40, 0, z1 - .34f}, {-32, h, z1});
        m.st = S(0xc8a83a, M_PLAIN, .8f);
        m.bbox({-39.9f, h - .02f, z1 - .345f}, {-32.1f, h + .003f, z1 - .29f});
        solidBox({-40, 0, z1 - .34f}, {-32, h, z1}, SF_CONCRETE);
      }
    }
    for (float x : {-40.35f, -31.65f}) {
      float za = 28.4f, zb = 31.6f, ya = CURB + .42f, yb = T + .42f, hw = .3f;
      m.st = stone;
      for (float s : {-1.f, 1.f}) {
        vec3 a{x + s * hw, 0, za}, b{x + s * hw, 0, zb}, c{x + s * hw, yb, zb}, d{x + s * hw, ya, za};
        if (s < 0)
          m.quad(a, b, c, d);
        else
          m.quad(b, a, d, c);
      }
      m.quad({x + hw, 0, za}, {x - hw, 0, za}, {x - hw, ya, za}, {x + hw, ya, za});
      m.quad({x - hw, 0, zb}, {x + hw, 0, zb}, {x + hw, yb, zb}, {x - hw, yb, zb});
      m.st = cap;
      m.quad({x - hw - .03f, ya + .01f, za}, {x + hw + .03f, ya + .01f, za}, {x + hw + .03f, yb + .01f, zb}, {x - hw - .03f, yb + .01f, zb});
      solid(SOL_WEDGE, {x, 0, (za + zb) * .5f}, {(zb - za) * .5f, 0, hw}, PI / 2, 0, ya, yb, SF_CONCRETE, true);
      for (float s : {-1.f, 1.f}) rail({{x + s * hw, yb + .01f, zb}, {x + s * hw, ya + .01f, za}}, SF_CONCRETE, "Hubba Ledge");
    }
    pipeRail({-36, T + .72f, 32.1f}, {-36, T + .72f, 31.2f}, .035f, S(0xb4b8bc, M_METAL, .3f, 0, .9f), nullptr, 2);
    rails.pop_back();
    pipeRail({-36, T + .72f, 31.2f}, {-36, CURB + .68f, 28.3f}, .035f, S(0xb4b8bc, M_METAL, .3f, 0, .9f), nullptr, 1.5f);
    rails.pop_back();
    rail({{-36, T + .72f, 32.1f}, {-36, T + .72f, 31.2f}, {-36, CURB + .68f, 28.3f}}, SF_METAL, "Seven-Stair Handrail");
    // the brick banks
    {
      float x0 = -27, x1 = -10, z0 = 27.4f;
      m.st = brick;
      m.quad({x1, CURB, z0}, {x0, CURB, z0}, {x0, T, 31}, {x1, T, 31});
      m.st = cap;
      for (float x : {x0, x1}) m.bbox({x - .12f, 0, 30.7f}, {x + .12f, T + .02f, 31});
      for (float s : {x0, x1}) {
        uint32_t i = m.vert({s, 0, z0}, {s == x0 ? -1.f : 1.f, 0, 0}, {0, 0});
        m.st = brick;
        m.vert({s, 0, 31}, {s == x0 ? -1.f : 1.f, 0, 0}, {3.6f, 0});
        m.vert({s, T, 31}, {s == x0 ? -1.f : 1.f, 0, 0}, {3.6f, T});
        m.tri(i, i + 1, i + 2);
      }
      solid(SOL_WEDGE, {(x0 + x1) * .5f, 0, (z0 + 31) * .5f}, {(31 - z0) * .5f, 0, (x1 - x0) * .5f}, PI / 2, 0, CURB, T, SF_BRICK);
    }
    ledge({-30.9f, T, 31.4f}, {-27.4f, T + .4f, 32.0f}, stone, SF_CONCRETE, "Terrace Ledge", cap);
    ledge({-9.6f, T, 31.4f}, {-6.3f, T + .4f, 32.0f}, stone, SF_CONCRETE, "Terrace Ledge", cap);
    // access ramp at the east end with its rail
    {
      float x0 = -6, x1 = 5, z0 = 39, z1 = 43;
      m.st = S(0xa8a298, M_SIDEWALK, .9f);
      m.quad({x0, T, z1}, {x1, CURB, z1}, {x1, CURB, z0}, {x0, T, z0});
      m.st = brick;
      m.quad({x1, CURB, z0}, {x0, CURB, z0}, {x0, T, z0}, {x1, CURB, z0});
      solid(SOL_WEDGE, {(x0 + x1) * .5f, 0, (z0 + z1) * .5f}, {(x1 - x0) * .5f, 0, (z1 - z0) * .5f}, PI, 0, CURB, T, SF_CONCRETE);
      pipeRail({x0 + .2f, T + .6f, z0 + .12f}, {x1 - .3f, CURB + .62f, z0 + .12f}, .032f, S(0x2a6a9a, M_METAL, .4f), "Access Ramp Rail", 2.2f);
    }
    // fountain
    {
      vec3 c = fountain;
      float r0 = fountainR;
      const int N = 20;
      std::vector<vec3> ring;
      for (int i = 0; i < N; i++) {
        float a = TAU * i / N, b = TAU * (i + 1) / N, y = CURB + .46f;
        vec3 o0{c.x + cosf(a) * r0, 0, c.z + sinf(a) * r0}, o1{c.x + cosf(b) * r0, 0, c.z + sinf(b) * r0}, i0 = lerp(c, o0, 1 - .5f / r0),
                                                                                                           i1 = lerp(c, o1, 1 - .5f / r0);
        auto up = [](vec3 p, float y) { return vec3{p.x, y, p.z}; };
        m.st = stone;
        m.quad(up(o1, CURB), up(o0, CURB), up(o0, y - .07f), up(o1, y - .07f));
        m.quad(up(i0, CURB), up(i1, CURB), up(i1, y), up(i0, y));
        m.st = cap;
        vec3 e0 = lerp(c, o0, 1 + .04f / r0), e1 = lerp(c, o1, 1 + .04f / r0);
        m.quad(up(e1, y - .07f), up(e0, y - .07f), up(e0, y), up(e1, y));
        m.quad(up(e1, y), up(e0, y), up(i0, y), up(i1, y));
        vec3 md = (o0 + o1 + i0 + i1) * .25f;
        solid(SOL_BOX, md, {len(o1 - o0) * .5f, 0, .26f}, atan2f(o1.z - o0.z, o1.x - o0.x), 0, y, y, SF_CONCRETE, true);
        ring.push_back(up(o0, y));
      }
      rail(ring, SF_CONCRETE, "Fountain Ledge", true);
      m.st = S(0x2a6a70, M_WATER, .05f, 0, .3f);
      m.cyl({c.x, fountainY - .01f, c.z}, {c.x, fountainY, c.z}, r0 - .48f, r0 - .48f, 40);
      m.st = stone;
      m.cyl({c.x, CURB, c.z}, {c.x, 1.05f, c.z}, .34f, .24f, 18);
      m.cyl({c.x, 1.05f, c.z}, {c.x, 1.3f, c.z}, .3f, 1.25f, 28, false);
      m.st = cap;
      m.cyl({c.x, 1.3f, c.z}, {c.x, 1.36f, c.z}, 1.28f, 1.28f, 28, false);
      m.st = S(0x2a6a70, M_WATER, .05f, 0, .6f);
      m.cyl({c.x, 1.31f, c.z}, {c.x, 1.33f, c.z}, 1.2f, 1.2f, 28);
      m.st = stone;
      m.cyl({c.x, 1.33f, c.z}, {c.x, 1.7f, c.z}, .16f, .1f, 14);
      solid(SOL_CYL, {c.x, 0, c.z}, {1.0f, 0, 1.0f}, 0, 0, 1.36f, 1.36f, SF_CONCRETE, true);
      emit.push_back({1, {c.x, 1.72f, c.z}});
    }
    planter({-43.4f, CURB, 12}, {-36.5f, CURB + .5f, 13.6f}, "Planter Ledge", 3);
    planter({-9.5f, CURB, 12}, {-2.8f, CURB + .5f, 13.6f}, "Planter Ledge", 4);
    ledge({-30, CURB, 11.9f}, {-23, CURB + .42f, 12.7f}, S(0x55504c, M_STONE, .5f, 0, 1), SF_CONCRETE, "Granite Ledge", S(0x6a6560, M_STONE, .35f, 0, 1));
    ledge({-42.6f, CURB, 17}, {-41.6f, CURB + .45f, 25}, S(0x55504c, M_STONE, .5f, 0, 1), SF_CONCRETE, "Granite Ledge", S(0x6a6560, M_STONE, .35f, 0, 1));
    slab({-34, CURB, 17}, {-27.5f, CURB + .20f, 19.8f}, S(0xa39c92, M_STONE, .7f, 0, 1), SF_CONCRETE);
    for (float z : {17.f, 19.8f}) rail({{-34, CURB + .2f, z}, {-27.5f, CURB + .2f, z}}, SF_CONCRETE, "Manual Pad");
    put(PR_BENCH, -39.6f, 14.7f, PI);
    put(PR_BENCH, -4.2f, 19.5f, -PI / 2);
    put(PR_BENCH, -29.3f, 37, PI / 2, 1.4f);
    put(PR_BENCH, -7.6f, 36.4f, -PI / 2, 1.4f);
    put(PR_PICNIC, -37.6f, 42.6f, .06f, CURB + 1.26f);
    put(PR_PICNIC, -28, 41.4f, -.1f, CURB + 1.26f);
    put(PR_PICNIC, -12.6f, 42.1f, .05f, CURB + 1.26f);
    unsigned lf[] = {0xd99a1e, 0xc8761c, 0xb7a52a, 0xa8451c, 0x8a9a30};
    tree(-41.6f, 12.8f, 7.5f, lf[0], 1, false);
    tree(-38.2f, 12.8f, 6.8f, lf[1], 2, false);
    tree(-7.8f, 12.8f, 7.2f, lf[2], 3, false);
    tree(-4.4f, 12.8f, 6.5f, lf[0], 4, false);
    tree(-42, 42.8f, 8, lf[3], 5);
    tree(-33, 43, 8.5f, lf[0], 6);
    tree(-24, 42.8f, 7.8f, lf[1], 7);
    tree(-16, 43, 8.3f, lf[4], 8);
    tree(-9, 42.6f, 7.5f, lf[2], 9);
    put(PR_LAMP, -33, 12.2f, 0);
    put(PR_LAMP, -3.5f, 27, PI);
    put(PR_TRASH, -31.6f, 12.4f);
    put(PR_TRASH, -29.1f, 33.9f, 0, 1.4f);
    djSet(-9.6f, 22.66f, 1.21f);
    popTent(-9.6f, 22.66f, 1.21f);
    groundArt({-6.4f, CURB, 17.3f}, {4.2f, 0, 0}, {0, 0, -2.0f}, tChalk[0]);
    put(PR_AFRAME, -20.9f, 8.0f, .3f);
  }
  void park() {
    quarter(41.1f, 25, 0, 1.15f, 8.5f, 1.85f, .85f, "East Quarter Pipe");
    quarter(4.9f, 26, PI, 1.15f, 6, 1.6f, .7f, "West Quarter Pipe");
    MB m = mb();
    // funbox: ramp up, table with a ledge and a kinked rail, ramp down
    float by = CURB, h = .85f, z0 = 22.4f, z1 = 27.6f;
    m.st = S(0xb08a5a, M_PLY, .5f);
    m.quad({15.4f, by + .004f, z1}, {18.6f, by + h, z1}, {18.6f, by + h, z0}, {15.4f, by + .004f, z0});
    m.quad({18.6f, by + h, z1}, {25, by + h, z1}, {25, by + h, z0}, {18.6f, by + h, z0});
    m.quad({25, by + h, z1}, {28.4f, by + .004f, z1}, {28.4f, by + .004f, z0}, {25, by + h, z0});
    m.st = S(0x5c4028, M_WOOD, .8f);
    for (float z : {z0, z1}) {
      m.quad({15.4f, by, z}, {28.4f, by, z}, {25, by + h, z}, {18.6f, by + h, z});
    }
    solid(SOL_WEDGE, {17, 0, 25}, {1.6f, 0, 2.6f}, 0, 0, by, by + h, SF_WOOD);
    solidBox({18.6f, 0, z0}, {25, by + h, z1}, SF_WOOD, true);
    solid(SOL_WEDGE, {26.7f, 0, 25}, {1.7f, 0, 2.6f}, PI, 0, by, by + h, SF_WOOD);
    for (float z : {z0, z1})
      sign({z == z1 ? 19.f : 24.6f, by + .12f, z + (z == z1 ? .01f : -.01f)}, {z == z1 ? 5.6f : -5.6f, 0, 0}, {0, .62f, 0}, z == z1 ? tTags[2] : tTags[5]);
    ledge({18.9f, by + h, 26.9f}, {24.7f, by + h + .32f, 27.5f}, S(0x2b2f33, M_METAL, .5f, 0, .2f), SF_CONCRETE, "Funbox Ledge",
          S(0xb8bcc0, M_METAL, .3f, 0, .9f));
    {
      std::vector<vec3> k{{19.6f, by + h + .42f, 23.4f}, {24.8f, by + h + .42f, 23.4f}, {28.0f, by + .5f, 23.4f}};
      Finish rs = S(0xd8301f, M_METAL, .35f);
      pipeRail(k[0], k[1], .034f, rs, nullptr, 2.6f, true);
      rails.pop_back();
      pipeRail(k[1], k[2], .034f, rs, nullptr, 1.6f, true);
      rails.pop_back();
      rail(k, SF_METAL, "Kinked Rail");
    }
    pipeRail({16, by + .42f, 17}, {28, by + .42f, 17}, .034f, S(0xf2c21a, M_METAL, .35f), "Flat Bar", 3, true);
    slab({17, by, 31}, {25, by + .22f, 33.6f}, S(0xb08a5a, M_PLY, .5f), SF_WOOD);
    for (float z : {31.f, 33.6f}) {
      m.st = S(0xb8bcc0, M_METAL, .3f, 0, .9f);
      m.bbox({17, by + .19f, z - .02f}, {25, by + .225f, z + .02f});
      rail({{17, by + .225f, z}, {25, by + .225f, z}}, SF_METAL, "Manual Pad");
    }
    kicker(32.4f, 17, PI, 1.2f, 1.1f, .55f, by);
    for (float z : {21.4f, 27.0f}) sign({2.34f, by + .18f, z}, {0, 0, 3.4f}, {0, 1.3f, 0}, z < 24 ? tTags[0] : tTags[7]);
    // hoop
    put(PR_HOOP, 40.6f, 38.4f, PI / 2 + PI, by);
    fence({9, by, 38.6f}, {38, by, 38.6f}, 3.2f);
    fence({12, by, 11.6f}, {21, by, 11.6f}, 3.2f);
    fence({27, by, 11.6f}, {43.5f, by, 11.6f}, 3.2f);
    put(PR_PICNIC, 33, 43.7f, 0, by);
    put(PR_DUMPSTER, 26, 42.6f, PI);
    put(PR_DUMPSTER, 23, 42.6f, PI);
    put(PR_LAMP, 30, 11.2f, PI / 2);
    tree(12, 41.5f, 8, 0xc8761c, 21);
    tree(18, 41.8f, 7.6f, 0xd99a1e, 22);
    tree(37, 41.8f, 7.2f, 0xa8451c, 23);
  }
  // Plywood on pallets with angle-iron edges: a manual pad for the street.
  void streetPad(float x0, float x1, float z0, float z1) {
    MB m = mb();
    m.st = S(0x8d6a40, M_WOOD, .8f);
    for (float x = x0 + .1f; x < x1 - .1f; x += .62f) m.bbox({x, 0, z0 + .06f}, {x + .10f, .09f, z1 - .06f});
    for (float z : {z0 + .06f, (z0 + z1) * .5f - .05f, z1 - .16f}) m.bbox({x0 + .06f, .02f, z}, {x1 - .06f, .08f, z + .10f});
    slab({x0, .09f, z0}, {x1, .15f, z1}, S(0xb08a5a, M_PLY, .5f), SF_WOOD, true);
    solidBox({x0, 0, z0}, {x1, .15f, z1}, SF_WOOD, true);
    for (float z : {z0, z1}) {
      m.st = S(0xb8bcc0, M_METAL, .3f, 0, .9f);
      m.bbox({x0, .115f, z - .015f}, {x1, .154f, z + .015f});
      rail({{x0, .154f, z}, {x1, .154f, z}}, SF_METAL, "Pallet Pad");
    }
  }
  void puddles() {
    R.pud = {{fountain.x, fountain.z, .001f, 1},
             {10.5f, -2.6f, 3.7f, .62f},
             {24, -5.0f, 13, .055f},
             {-23, 3.6f, 1.9f, .5f},
             {-7, -3.4f, 1.5f, .6f},
             {45, 2.9f, 2.2f, .5f},
             {-47, 3.1f, 1.8f, .55f},
             {14.5f, 4.6f, 1.5f, .4f},
             {-13.2f, 22.8f, 1.2f, .8f},
             {33, 28.8f, 1.7f, .7f},
             {60, 2.2f, 1.6f, .6f}};
  }
  void street() {
    for (float x : {-66.f, -44.f, -21.f, 3.f, 27.f, 49.f, 68.f}) put(PR_LAMP, x, -6.45f, PI / 2);
    for (float x : {-60.f, -40.f, -12.f, 16.f, 40.f, 62.f}) put(PR_LAMP, x, 6.45f, -PI / 2);
    put(PR_HYDRANT, 10, -6.7f, PI / 2);
    emit.push_back({0, vec3{10, CURB + .4f, -6.7f} + yawDir(PI / 2) * .22f});
    put(PR_HYDRANT, -55, 6.7f);
    put(PR_HYDRANT, 57, 6.7f);
    put(PR_MAILBOX, -6, -6.75f, PI / 2);
    put(PR_MAILBOX, 37, 6.8f, -PI / 2);
    for (int i = 0; i < 4; i++) put(newsKind(i), -9.3f + i * .55f, -6.75f, PI / 2);
    for (int i = 0; i < 3; i++) put(newsKind(i + 1), 46.2f + i * .55f, 6.8f, -PI / 2);
    for (vec2 p : {vec2{-37.3f, -6.8f}, vec2{21.6f, -6.8f}, vec2{60, -6.8f}, vec2{-19, 6.9f}, vec2{34.6f, 6.9f}, vec2{-1, 6.9f}}) put(PR_TRASH, p.x, p.y);
    put(PR_PHONE, -3.2f, -6.8f, PI / 2 + PI);
    put(PR_PHONE, 24, -6.9f, PI / 2 + PI);
    put(PR_PHONE, -30, 7, PI / 2);
    tree(-57, -7.2f, 7.5f, 0xb7a52a, 31);
    tree(-34.5f, -7.4f, 7, 0xd99a1e, 32);
    tree(14.5f, -7.3f, 7.6f, 0xc8761c, 33);
    tree(33, -7.3f, 6.8f, 0xd99a1e, 34);
    tree(56, -7.3f, 7.4f, 0x8a9a30, 35);
    tree(-66, 7.4f, 7, 0xc8761c, 36);
    tree(66, 7.4f, 7.2f, 0xb7a52a, 37);
    // the street line, west to east: quarter, pad, kicker over the table, bar, gap, kicker to barrier, box, pad, quarter
    quarter(-67.2f, .4f, PI, 1.15f, 2.6f, 1.5f, .6f, "West Barricade Quarter", 0);
    streetPad(-59.6f, -54.4f, -.6f, 1.4f);
    kicker(-48.3f, .8f, 0, 1.1f, 1.1f, .5f);
    put(PR_PICNIC, -44, .8f, 0, 0);
    pipeRail({-28, .36f, 1.2f}, {-19, .36f, 1.2f}, .034f, S(0x2f8fd0, M_METAL, .35f), "Street Bar", 3, true);
    kicker(-9, .3f, 0, 1.3f, 1.25f, .72f);
    kicker(-1.5f, .3f, PI, 1.3f, 1.25f, .72f);
    put(PR_CONE, -5.6f, .9f, 0, 0);
    put(PR_CONE, -5.2f, -.3f, 0, 0);
    put(PR_CONE, -4.9f, .3f, 0, 0);
    kicker(13.4f, 2.4f, 0, 1.1f, 1.0f, .5f);
    jersey(19, 2.4f, 0, 4, 0xb8b2a6, 0);
    jersey(23, 2.4f, 0, 4, 0xb8b2a6, 2);
    {
      float y = rails.back().p[0].y;
      rails.pop_back();
      rails.pop_back();
      rail({{17, y, 2.4f}, {25, y, 2.4f}}, SF_CONCRETE, "Jersey Barrier");
    }
    ledge({36, 0, .6f}, {43, .42f, 1.3f}, S(0x2f6a4a, M_PLY, .7f), SF_WOOD, "DIY Box", S(0xb8bcc0, M_METAL, .3f, 0, .9f));
    streetPad(50.4f, 56, -.6f, 1.4f);
    quarter(67.2f, .4f, 0, 1.15f, 2.6f, 1.5f, .6f, "East Barricade Quarter", 0);
    {
      MB m = mb();
      m.st = S(0xb8bcc0, M_METAL, .3f, 0, .9f);
      m.bbox({-22, CURB - .07f, -6.02f}, {-12, CURB + .004f, -5.985f});
      rail({{-22, CURB + .004f, -6.0f}, {-12, CURB + .004f, -6.0f}}, SF_METAL, "Steel Curb");
    }
    manhole(-14, -1.2f, true);
    manhole(31, -.8f, false);
    manhole(46.5f, -1.9f, true);
    put(PR_STEAMSTACK, 62.4f, -4.0f, 0, 0);
    for (int i = 0; i < 5; i++) put(PR_CONE, 62.4f + cosf(i * 1.25f + .5f) * 1.15f, -4.0f + sinf(i * 1.25f + .5f) * 1.15f, 0, 0);
    for (float x : {-70.4f, 70.4f})
      for (int i = 0; i < 4; i++) put(PR_SAWHORSE, x, -4.3f + i * 2.9f, PI / 2 + (i % 2 ? .05f : -.04f), 0);
    put(PR_ORANGE_BARRIER, 66.2f, -4.3f, .22f, 0);
    put(PR_ROADSIGN, 59.6f, -3.1f, PI, 0);
    subway(-52, -46.5f, 7.0f, 8.6f);
    put(PR_SHELTER, 51.5f, 7.6f, 0);
    put(PR_HOTDOG, -13.5f, 7.6f, 0);
    for (int i = 0; i < 5; i++) put(PR_SHED, -28.0f + i * 3.0f, -11.0f, PI / 2);
    {  // loading dock with a steel edge, and a sloped cellar hatch
      Finish c = S(0x8a857c, M_STONE, .85f, 0, 1);
      slab({40, 0, -11.5f}, {50, 1.0f, -9.6f}, c, SF_CONCRETE);
      MB m = mb();
      m.st = S(0xd6a21c, M_METAL, .5f, 0, .3f);
      m.bbox({40, .94f, -9.63f}, {50, 1.01f, -9.57f});
      rail({{40, 1.01f, -9.6f}, {50, 1.01f, -9.6f}}, SF_METAL, "Loading Dock");
      for (float x : {41.5f, 45.f, 48.5f}) {
        m.st = S(0x18181a, M_RUBBER, .9f);
        m.bbox({x - .15f, .4f, -9.6f}, {x + .15f, .85f, -9.5f});
      }
      kicker(51.8f, -10.55f, PI, 1.8f, .95f, .86f, CURB);
      m.st = S(0x4a5254, M_METAL, .5f, 0, .5f);
      m.quad({26.2f, CURB + .02f, -9.7f}, {28.8f, CURB + .02f, -9.7f}, {28.8f, CURB + .62f, -11.4f}, {26.2f, CURB + .62f, -11.4f});
      m.st = S(0x2a2e30, M_METAL, .6f);
      m.quad({27.485f, CURB + .024f, -9.7f}, {27.515f, CURB + .024f, -9.7f}, {27.515f, CURB + .624f, -11.4f}, {27.485f, CURB + .624f, -11.4f});
      m.st = S(0xb8bcc0, M_METAL, .3f, 0, .9f);
      for (float q : {27.25f, 27.75f}) m.cyl({q, CURB + .24f, -10.22f}, {q, CURB + .31f, -10.42f}, .014f, .014f, 5);
      m.st = S(0x8a857c, M_STONE);
      m.bbox({26.05f, 0, -11.5f}, {26.2f, CURB + .66f, -9.7f});
      m.bbox({28.8f, 0, -11.5f}, {28.95f, CURB + .66f, -9.7f});
      solid(SOL_WEDGE, {27.5f, 0, -10.55f}, {.85f, 0, 1.3f}, -PI / 2, 0, CURB, CURB + .62f, SF_METAL, true);
    }
    // kerb clutter, kept out of the walking lanes
    for (float x : {-63.4f, -56.f, -53.6f, -45.6f, -42.2f, -35.9f, -29.4f, 23.2f, 30.1f, 38.2f, 52.9f, 59.1f}) put(PR_METER, x, -6.25f, PI / 2);
    for (float x : {-67.2f, -61.f, -50.8f, 45.6f, 54.2f, 60.4f}) put(PR_METER, x, 6.25f, -PI / 2);
    put(PR_GARBAGE, -47.4f, -6.85f, 4);
    put(PR_GARBAGE, 31.0f, -6.85f, 8);
    put(PR_GARBAGE, 52.4f, -6.95f, 12);
    put(PR_GARBAGE, 29.8f, 7.0f, 15);
    put(PR_GARBAGE, -62.6f, 7.1f, 19);
    put(PR_BIKERACK, 18.2f, -6.98f, 0);
    put(PR_BIKERACK, -25.6f, 7.0f, 0);
    put(PR_BIKERACK, 5.5f, 7.0f, 0);
    put(PR_CDTABLE, 9.6f, 7.0f, 0);
    put(PR_COUCH, 25.4f, 7.05f, 0);
    put(PR_FRUITSTAND, -2.2f, -10.42f, 0);
    put(PR_CRATES, 1.1f, -11.02f, 0);
    {
      MB m = mb();
      crate(m, {-7.3f, CURB, 23.9f}, .5f, 0xf2c21a);
    }
    put(PR_GUMBALL, 24.0f, -11.1f, 0);
    put(PR_GUMBALL, 24.4f, -11.1f, 0);
    put(PR_AFRAME, 12.4f, -10.5f, .1f);
    put(PR_AFRAME, -9.4f, -10.5f, -.1f);
    // overhead: banners, bulbs, pennants, and somebody's old sneakers
    const float N = -11.35f, SL = 6.45f, LY = 7.12f;
    auto cross_ = [&](float x, float w, vec4 uv, float h) {
      vec3 a{x, 7.9f, N}, b{x, LY, SL};
      wire({a, b}, .011f);
      vec3 d = (b - a) / (b.z - a.z), q = a + d * (-w * .5f - 1.2f - a.z);
      banner(q - vec3{0, h, 0}, d * w, h, uv);
      wire({a - vec3{0, h + .5f, 0}, q - vec3{0, h, 0}}, .008f);
      wire({q + d * w - vec3{0, h, 0}, b - vec3{0, h + .3f, 0}}, .008f);
    };
    cross_(-12, 9.0f, tBanner, 1.31f);
    cross_(40, 7.6f, tBanner2, 1.37f);
    for (auto &q : {vec4{-24, -12, 0, 1}, vec4{0, -12, 0, 1}, vec4{0, 16, 0, 1}, vec4{26, 16, 0, 1}, vec4{26, 40, 0, 1}, vec4{-24, -40, 0, 1}})
      stringLights({q.x, 9.0f, N}, {q.y, LY, SL}, .55f);
    stringLights({-12, LY, SL}, {-3.5f, LY, 27}, .7f);
    stringLights({-3.5f, LY, 27}, {-33, LY, 12.2f}, 1.3f);
    stringLights({30, LY, 11.2f}, {43.9f, 7.6f, 24}, .6f);
    pennants({8, 8.6f, N}, {16, LY - .2f, SL}, .5f, 1);
    pennants({52, 8.6f, N}, {40, LY - .2f, SL}, .5f, 2);
    pennants({-33, LY, 12.2f}, {-43.9f, 7.8f, 28}, .6f, 3);
    pennants({-3.5f, LY - .2f, 27}, {-9.5f, 6.4f, 44.9f}, .6f, 4);
    pennants({-46, 8.8f, N}, {-40, LY - .2f, SL}, .5f, 5);
    laundry({-43.0f, 8.6f, 34.5f}, {-37, 8.5f, 43.9f}, 3);
    laundry({43.2f, 8.4f, 36}, {37.4f, 8.5f, 43.9f}, 8);
    {
      auto w = sag({33, 8.8f, N}, {40, LY, SL}, .4f, 16);
      wire(w, .010f);
      sneakers(w[7], 0xf4f0e6, 1);
      sneakers(w[8], 0xb3141b, 2);
      auto v = sag({-35, 9.0f, N}, {-40, LY, SL}, .4f, 16);
      wire(v, .010f);
      sneakers(v[8], 0x1f5fae, 3);
    }
    for (float x : {-44.f, -21.f, 3.f, 27.f, 49.f}) polePennant(x, -6.45f, 4.1f, 1, (int)fabsf(x));
    for (float x : {-40.f, -12.f, 16.f, 62.f}) polePennant(x, SL, 4.1f, -1, (int)(fabsf(x) / 4));
    groundArt({2.6f, 0, -3.0f}, {0, 0, 3.8f}, {1.85f, 0, 0}, tChalk[1]);
  }
  void city() {
    const vec3 E{1, 0, 0}, S_{0, 0, 1};
    struct B {
      float w;
      BStyle b;
      std::vector<int> s;
    };
    std::vector<B> north = {
        {14, {0x8a4632, 0xb8a88c, M_BRICK, 4, 3.4f, 0, true, true}, {18, 9}},   {12, {0x5a3a30, 0xc8bca4, M_BRICK, 5, 3.0f, 0, true, false}, {-1, 4}},
        {16, {0xb9ae98, 0xd4cab4, M_STONE, 5, 3.2f, 2, false, true}, {13, 6}},  {15, {0x3f5a58, 0x7a9a94, M_PLAIN, 4, 3.0f, 1, false, false}, {3, 11}},
        {13, {0x9c5238, 0xcabfa4, M_BRICK, 5, 3.25f, 0, true, true}, {1, 15}},  {14, {0xc7a27a, 0xe0d2b4, M_BRICK, 4, 3.5f, 0, true, false}, {0, 2}},
        {14, {0x74382c, 0xb0a08a, M_BRICK, 6, 3.5f, 0, true, true}, {5, 16}},   {13, {0xcfc8b8, 0xe8e2d2, M_PLAIN, 4, 3.2f, 1, false, false}, {7, 12}},
        {14, {0x6a4438, 0x8c7c6a, M_BRICK, 4, 4.6f, 3, false, true}, {}},       {13, {0x935040, 0xc4b69c, M_BRICK, 5, 3.2f, 0, true, false}, {8, 14}},
        {12, {0xa89a84, 0xcabea6, M_STONE, 6, 3.0f, 2, false, false}, {19, 10}}};
    float x = -75;
    int sd = 11;
    for (auto &b : north) {
      building({x, CURB, -11.5f}, E, S_, b.w, b.b, b.s, sd++);
      x += b.w;
    }
    std::vector<B> rear = {{15, {0x7c4030, 0xb0a08a, M_BRICK, 2, 3.7f, 0, true, false}, {}},  {14, {0xb09a7c, 0xd0c4a8, M_BRICK, 3, 3.4f, 0, false, true}, {}},
                           {15, {0x5c3830, 0x9a8a76, M_BRICK, 2, 4.6f, 3, false, false}, {}}, {14, {0x94543c, 0xc4b69c, M_BRICK, 3, 3.4f, 0, true, true}, {}},
                           {16, {0x8a8276, 0xb4ac9c, M_STONE, 2, 3.2f, 2, false, false}, {}}, {14, {0x6e3a2e, 0xb0a08a, M_BRICK, 3, 3.4f, 0, true, false}, {}}};
    x = 44;
    for (auto &b : rear) {
      building({x, CURB, 45}, -E, -S_, b.w, b.b, b.s, sd++, 14);
      x -= b.w;
    }
    building({-44, CURB, 11}, -E, -S_, 16, {0x8a4a36, 0xc4b69c, M_BRICK, 3, 3.2f, 0, false, true}, {20, 21}, sd++, 34, 1);
    building({-60, CURB, 11}, -E, -S_, 15, {0xb4a68c, 0xd8ccb0, M_STONE, 4, 3.0f, 2, false, false}, {22, 17}, sd++, 34);
    building({75, CURB, 11}, -E, -S_, 15, {0x6a3c30, 0xb8a88c, M_BRICK, 3, 3.7f, 0, true, true}, {2, 9}, sd++, 34);
    building({60, CURB, 11}, -E, -S_, 16, {0x9c8a70, 0xc8bca4, M_BRICK, 3, 3.2f, 0, false, false}, {11, 3}, sd++, 34, 2);
    flanks();
    backs();
    {
      MB m = facade({0, CURB, -11.5f}, E, S_);
      struct Bs {
        float x;
        int k;
        unsigned e;
      };
      for (Bs b : {Bs{-17.5f, 0, 0xd8301f}, Bs{-5.4f, 5, 0xf28a30}, Bs{8.6f, 1, 0x1a7a3c}, Bs{22.6f, 3, 0x60c0ff}, Bs{49.5f, 6, 0xf5c518},
                   Bs{62.6f, 2, 0xff4060}, Bs{63.5f, 7, 0xd8301f}})
        bladeSign(m, b.x, 5.0f + (b.k == 3 ? 3.3f : 0), .92f, 3.25f, tBlade[b.k], b.e);
      decal(m, {.3f, 7.75f, 1.13f}, {2.6f, 0, 0}, {0, 1.36f, 0}, tFlag);
      MB s = facade({-44, CURB, 11}, -E, -S_);
      bladeSign(s, 7.9f, 5.0f, .92f, 3.25f, tBlade[4], 0xff3030);
    }
    billboard({-22, 11.04f, 48}, 13.5f, 6.4f, PI, 1, 3.2f);
    billboard({7.5f, 11.04f, 48}, 12.5f, 6.0f, PI, 0, 3.2f);
    billboard({29.5f, 17.64f, -14.3f}, 11, 5.3f, 0, 5, 3.f);
    billboard({-55, 20.94f, -14.3f}, 10.5f, 5.1f, 0, 3, 3.f);
  }
  // The two long party walls that frame the plaza and the park, facing west (x = 44) and east (x = -44).
  void flanks() {
    MB m = facade({44, CURB, 11}, {0, 0, 1}, {-1, 0, 0});
    partyWall(m, 34, 0xb09a80, {"wb        wbw ", "wwbwpw        ", "wbwwbw        "}, 71);
    const float bk = .215f, cs = .075f;
    decal(m, {77 * bk, 98 * cs, .012f}, {79 * bk, 0, 0}, {0, 94 * cs, 0}, tGhost[0], .03f);
    decal(m, {26 * bk, 25 * cs, .012f}, {79 * bk, 0, 0}, {0, 69 * cs, 0}, tGraf, .055f);
    fireEscape(m, 2.75f, 6.6f, 7.6f, 2, 3.3f, 3);
    floods(m, 6.4f, 21.8f, 7.18f, 5);
    downpipe(m, .5f, 0, 15.1f);
    downpipe(m, 23.6f, 0, 15.1f);
    vine(m, 28.6f, 0, 5.6f, 7.4f, 460, 5);
    steelDoor(m, 24.4f, 0);
    barWindow(m, 1.3f, 1.3f, 1.5f, 1.2f, 3);
    decal(m, {3.1f, .5f, .012f}, {2.3f, 0, 0}, {0, .96f, 0}, tTags[3]);
    decal(m, {25.9f, .9f, .014f}, {2.6f, 0, 0}, {0, 1.1f, 0}, tTags[1]);
    MB w = facade({-44, CURB, 45}, {0, 0, -1}, {1, 0, 0});
    partyWall(w, 34, 0x96543f, {"w bw          ", "wbwwb         ", "bwwbw         "}, 83);
    decal(w, {77 * bk, 98 * cs, .012f}, {79 * bk, 0, 0}, {0, 94 * cs, 0}, tGhost[1], 0, {.86f, .86f, .86f});
    decal(w, {15.05f, 16 * cs, .012f}, {81 * bk, 0, 0}, {0, 67 * cs, 0}, tMural, 0, {.80f, .80f, .80f});
    fireEscape(w, 5.3f, 6.4f, 7.6f, 2, 3.3f, 9);
    downpipe(w, 14.3f, 0, 15.1f);
    downpipe(w, 33.5f, 0, 15.1f);
    vine(w, 9.6f, 1.26f, 4.4f, 6.4f, 420, 7);
    steelDoor(w, 3.4f, 1.26f);
    barWindow(w, 6.1f, 2.5f, 1.5f, 1.2f, 9);
    decal(w, {.5f, 1.7f, .012f}, {2.5f, 0, 0}, {0, 1.05f, 0}, tTags[6]);
    meters(w, 8.1f, 2.0f);
    // painted trunk-maker's sign on the tall tenement, above its neighbour's roof
    MB g = facade({9, CURB, -27.5f}, {0, 0, 1}, {-1, 0, 0});
    vec4 uv = tGhost[2];
    uv.x = lerp(uv.x, uv.z, 5 / 79.f);
    decal(g, {0, 236 * cs, .012f}, {74 * bk, 0, 0}, {0, 88 * cs, 0}, uv, .02f);
  }
  static void floods(MB &m, float a, float b, float y, int n) {
    for (int i = 0; i < n; i++) {
      float x = lerp(a, b, (float)i / (n - 1));
      m.st = S(0x24282a, M_METAL, .5f);
      m.cyl({x, y, 0}, {x, y + .12f, .85f}, .018f, .018f, 5, false);
      m.cyl({x, y + .10f, .86f}, {x, y + .24f, .78f}, .15f, .06f, 10);
      m.st = S(0xffe2b0, M_GLOW, .5f, .5f);
      m.cyl({x, y + .09f, .865f}, {x, y + .10f, .86f}, .12f, .12f, 10);
    }
  }
  // Ground floors behind the terrace and the park: service doors, gates, barred windows, pipes, paint.
  void backs() {
    const vec3 r{-1, 0, 0}, n{0, 0, -1};
    const float T = 1.26f;
    auto at = [&](float x) { return facade({x, CURB, 45}, r, n); };
    auto tag = [&](MB &m, float x, float y, float w, int k) { decal(m, {x, y, .013f}, {w, 0, 0}, {0, w * .417f, 0}, tTags[k & 7]); };
    auto post = [&](MB &m, float x, float y, int k, int c) {
      for (int i = 0; i < c; i++) decal(m, {x + i * .60f, y + (i * 7 % 3) * .03f, .012f}, {.57f, 0, 0}, {0, .79f, 0}, tPosters[(k + i) % 12]);
    };
    {
      MB m = at(44);
      rollGate(m, 1.0f, 0, 3.4f, 2.9f, tDock);
      steelDoor(m, 5.6f, 0);
      barWindow(m, 7.9f, 1.4f, 1.6f, 1.2f, 1);
      tag(m, 10.4f, .5f, 3.3f, 3);
      downpipe(m, 14.7f, 0, 11);
      meters(m, 7.9f, 2.95f);
    }
    {
      MB m = at(29);
      steelDoor(m, .7f, 0);
      barWindow(m, 3.0f, 1.5f, 1.6f, 1.1f, 2);
      tag(m, 5.3f, 1.55f, 3.6f, 5);
      rollGate(m, 9.8f, 0, 3.3f, 2.8f, tGate, 2);
    }
    {
      MB m = at(15);
      rollGate(m, .9f, 0, 3.7f, 3.1f, tDock);
      post(m, 5.2f, 1.1f, 6, 4);
      steelDoor(m, 8.0f, 0);
      tag(m, 9.7f, .9f, 3.6f, 0);
      downpipe(m, 14.7f, 0, 11);
    }
    {
      MB m = at(0);
      vine(m, .3f, .3f, 5.0f, 6.5f, 420, 21);
      steelDoor(m, 7.2f, T);
      barWindow(m, 9.0f, T + 1.2f, 1.6f, 1.1f, 4);
      tag(m, 11.0f, T + .5f, 2.7f, 1);
    }
    {
      MB m = at(-14);
      steelDoor(m, .8f, T);
      post(m, 2.5f, T + .9f, 3, 5);
      tag(m, 6.0f, T + .5f, 3.4f, 4);
      rollGate(m, 9.8f, T, 3.2f, 2.5f, tGate, 5);
      tag(m, 13.2f, T + 1.1f, 2.5f, 2);
    }
    {
      MB m = at(-30);
      downpipe(m, .3f, 0, 14);
      barWindow(m, 1.2f, T + 1.2f, 1.7f, 1.1f, 7);
      tag(m, 3.3f, T + .4f, 3.5f, 7);
      steelDoor(m, 7.4f, T);
      meters(m, 9.2f, T + 1.0f);
      post(m, 10.9f, T + .8f, 0, 4);
    }
    // warehouse behind the loading dock
    MB m = facade({36, CURB, -11.5f}, {1, 0, 0}, {0, 0, 1});
    steelDoor(m, .7f, 0);
    post(m, 2.2f, 1.1f, 0, 3);
    post(m, 2.2f, 1.95f, 5, 3);
    rollGate(m, 5.0f, .86f, 3.5f, 2.45f, tDock);
    rollGate(m, 9.4f, .86f, 3.5f, 2.45f, tGate, 1);
    decal(m, {7.1f, 3.72f, .02f}, {3.6f, 0, 0}, {0, .5f, 0}, tCrown);
    floods(m, 5.4f, 12.6f, 4.05f, 3);
    downpipe(m, 13.7f, 0, 17);
  }
