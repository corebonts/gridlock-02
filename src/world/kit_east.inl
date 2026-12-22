  // ---- the East Side landmarks and Central Park ----------------------------
  // Every landmark is one function that draws both versions. `nr` (near) adds relief, street-level detail, props and solids; outline, heights and colours are
  // shared, so the swap is hard to see.
  struct East {
    Kit &k;
    const bool nr;
    MB m;
    East(Kit &kit, bool near_) : k(kit), nr(near_), m(&kit.mesh) {}
    inline static vec4 tHall, tMarq, tBill, tRelief, tClock, tTerm, tTrans, tRose, tDoor, tLancet, tMuseum, tBan[3], tDeco, tFrieze, tCiti, tHotel, tConcert,
        tPost[3], tZoo, tRink, tBoat, tMosaic, tFlags[12], tClosed, tEntry, tLobby, tSussex, tMerid, tLyra, tLow, tMarket, tAwn, tVaria, tStudio, tTile,
        tPlaque;
    const float C = CURB;
    std::vector<vec4> keep;  // keep: x0 x1 z0 z1 of places where street() must not plant lamps or trees

    // ---- finishes ----
    static Finish lime(float k = 1) { return S(rgb(0xc6bba2) * k, M_STONE, .8f, 0, .8f); }
    static Finish granite(unsigned c = 0x8d8a86) { return S(c, M_STONE, .55f, 0, .9f); }
    static Finish gold() { return S(0xe6b04a, M_METAL, .30f, .02f, .85f); }
    static Finish bronze() { return S(0x5a4630, M_METAL, .42f, 0, .6f); }
    static Finish steel() { return S(0xd4d8de, M_METAL, .22f, 0, .95f); }
    static Finish iron() { return S(0x23282a, M_METAL, .5f, 0, .25f); }
    static Finish verdigris(float k = 1) { return S(rgb(0x6fa08c) * k, M_ROOF, .8f); }
    static Finish roofing() { return S(0x5e5850, M_ROOF, .95f); }
    static Finish dark() { return S(0x14171a, M_PLAIN, .35f); }
    static Finish lit(unsigned c, float e = .4f) { return S(c, M_GLOW, .5f, e); }
    static Finish face(unsigned c, int style) {
      return S(c, M_FACADE, .85f, 0, style / 8.f);
    }  // see M_FACADE: 0 tenement 1 pre-war 2 post-war 3 ribbed 4 concrete grid 5 glass and panel 6 loft 7 dark brick
    static Finish curtain(unsigned c, int tint) { return S(c, M_CURTAIN, .12f, 0, tint / 8.f); }  // 0 blue-green 1 bronze 2 silver 3 black 4 green 5 clear blue

    // ---- outlines, wound so that walking along an edge keeps the outside on the right hand of someone facing the wall ----
    static Poly rc(float x0, float x1, float z0, float z1) { return {{x0, z1}, {x1, z1}, {x1, z0}, {x0, z0}}; }
    static Poly cham(float x0, float x1, float z0, float z1, float c) {
      return {{x0 + c, z1}, {x1 - c, z1}, {x1, z1 - c}, {x1, z0 + c}, {x1 - c, z0}, {x0 + c, z0}, {x0, z0 + c}, {x0, z1 - c}};
    }
    static Poly ngon(float x, float z, float r, int n, float ph = 0) {
      Poly p;
      for (int i = 0; i < n; i++) {
        float a = ph - TAU * i / n;
        p.push_back({x + cosf(a) * r, z + sinf(a) * r});
      }
      return p;
    }
    MB fr(vec2 a, vec2 b, float y) {
      vec2 d = norm(b - a);
      return k.facade({a.x, y, a.y}, {d.x, 0, d.y}, {-d.y, 0, d.x});
    }  // wall space along a..b: x along, y up, z out

    // ---- massing ----
    void solidP(const Poly &p, float y0, float y1, int surf = SF_CONCRETE) {
      if (!nr) return;
      for (size_t i = 0; i + 2 < p.size(); i += 4) {
        Poly q = {p[0]};
        for (size_t j = i + 1; j < std::min(p.size(), i + 6); j++) q.push_back(p[j]);
        if (q.size() > 2) k.solidPoly(q, y0, y1, surf);
      }
    }
    void box(vec3 lo, vec3 hi, Finish f, int surf = -1, bool thin = false, int skip = 0) {
      m.st = f;
      m.bbox(lo, hi, skip);
      if (surf >= 0 && nr) k.solidBox(lo, hi, surf, thin);
    }
    // One wall. Window materials get whole bays and storeys: v0 is the height above the pavement their grid starts from.
    void wall(vec2 a, vec2 b, float y0, float y1, Finish f, int seed = 0, float v0 = -1) {
      vec3 p{a.x, y0, a.y}, q{b.x, y0, b.y}, u{0, y1 - y0, 0};
      m.st = f;
      if (f.mat != M_FACADE && f.mat != M_CURTAIN) {
        m.quad(p, q, q + u, p + u);
        return;
      }
      float md = f.mat == M_FACADE ? 3.2f : 1.6f, w = std::max(1.f, roundf(len(q - p) / md)) * md, v = v0 < 0 ? y0 - C : v0, s = (seed % 29 + 1) * 64.f;
      m.quadUV(p, q, q + u, p + u, {s, v, s + w, v + y1 - y0});
    }
    void walls(const Poly &p, float y0, float y1, Finish f, int seed = 0, float v0 = -1) {
      for (size_t i = 0; i < p.size(); i++) wall(p[i], p[(i + 1) % p.size()], y0, y1, f, seed + (int)i, v0);
    }
    void lid(const Poly &p, float y, Finish f) { k.padPoly(p, y, f, Finish(), 0); }
    void prism(const Poly &p, float y0, float y1, Finish f, int seed = 0, float v0 = -1, bool solid = true) {
      walls(p, y0, y1, f, seed, v0);
      lid(p, y1, roofing());
      if (solid) solidP(p, y0, y1);
    }
    // A string course or cornice of height h standing d off the wall.
    void course(const Poly &p, float y, float h, float d, Finish f) {
      for (size_t i = 0; i < p.size(); i++) {
        vec2 a = p[i], b = p[(i + 1) % p.size()];
        MB w = fr(a, b, y);
        w.st = f;
        w.bbox({-d, 0, -.3f}, {len(b - a) + d, h, d}, nr ? 16 : 16 | 3);
      }
    }
    void cornice(const Poly &p, float y, float h, float d, Finish f, bool dentils = true) {
      if (!nr) {
        course(p, y, h, d, f);
        return;
      }
      for (size_t i = 0; i < p.size(); i++) {
        vec2 a = p[i], b = p[(i + 1) % p.size()];
        float L = len(b - a);
        MB w = fr(a, b, y);
        w.st = f;
        w.bbox({-d * .3f, 0, 0}, {L + d * .3f, h * .3f, d * .3f}, 16);
        w.bbox({-d * .55f, h * .3f, 0}, {L + d * .55f, h * .55f, d * .55f}, 16);
        w.bbox({-d, h * .55f, -.4f}, {L + d, h * .86f, d}, 16);
        w.bbox({-d * 1.1f, h * .86f, -.4f}, {L + d * 1.1f, h, d * 1.1f}, 16);
        if (dentils) {
          float s = std::max(.7f, h * .5f);
          int n = (int)(L / s);
          for (int j = 0; j < n; j++) w.bbox({(j + .25f) * L / n, h * .3f, d * .5f}, {(j + .75f) * L / n, h * .55f, d * .85f}, 16 | 8);
        }
      }
    }
    void parapet(const Poly &p, float y, float h, Finish f, float t = .35f) {
      for (size_t i = 0; i < p.size(); i++) {
        vec2 a = p[i], b = p[(i + 1) % p.size()];
        MB w = fr(a, b, y);
        w.st = f;
        w.bbox({0, 0, -t}, {len(b - a), h, 0}, 4);
      }
    }
    // Vertical piers standing off a wall, one per `step`, so that a tall flat wall catches the light.
    void ribs(vec2 a, vec2 b, float y0, float y1, float step, float w, float d, Finish f, bool ends = true) {
      if (!nr) return;
      float L = len(b - a);
      int n = std::max(1, (int)roundf(L / step));
      MB q = fr(a, b, y0);
      q.st = f;
      for (int i = ends ? 0 : 1; i <= n - (ends ? 0 : 1); i++) {
        float x = clampf(L * i / n, w * .5f, L - w * .5f);
        q.bbox({x - w * .5f, 0, 0}, {x + w * .5f, y1 - y0, d}, 16 | 4);
      }
    }
    void ribs(const Poly &p, float y0, float y1, float step, float w, float d, Finish f) {
      for (size_t i = 0; i < p.size(); i++) ribs(p[i], p[(i + 1) % p.size()], y0, y1, step, w, d, f);
    }
    // A stepped tower: each tier stands on the one below. Near ones get piers, belt courses and parapets.
    struct Tier {
      Poly p;
      float y1;
    };
    void tower(const std::vector<Tier> &t, float y0, Finish f, Finish trim, int seed, float ribStep = 0, float ribW = .7f, float ribD = .35f, float v0 = -1) {
      float y = y0;
      for (size_t i = 0; i < t.size(); i++) {
        float v = v0 < 0 ? -1 : v0 + y - y0;
        prism(t[i].p, y, t[i].y1, f, seed + (int)i * 5, v);
        if (ribStep > 0) ribs(t[i].p, y, t[i].y1 + .6f, ribStep, ribW, ribD, trim);
        if (nr)
          parapet(t[i].p, t[i].y1, 1.1f, trim);
        else
          course(t[i].p, t[i].y1 - .4f, 1.3f, .15f, trim);
        y = t[i].y1;
      }
    }
    // Rooftop clutter: lift housings, cooling towers, ducts.
    void plant(float x0, float x1, float z0, float z1, float y, int seed) {
      Rng r(seed);
      float w = x1 - x0, d = z1 - z0;
      box({x0 + w * .3f, y, z0 + d * .3f}, {x0 + w * .7f, y + r.r(3, 5.5f), z0 + d * .7f}, S(0x8a8478, M_BRICK, .9f), SF_CONCRETE);
      if (!nr) return;
      for (int i = 0; i < 5; i++) {
        float a = r.r(x0 + 1.6f, x1 - 3.5f), b = r.r(z0 + 1.6f, z1 - 3.5f);
        box({a, y + .5f, b}, {a + r.r(1.2f, 2.6f), y + r.r(1.6f, 2.8f), b + r.r(1.2f, 2.4f)}, S(0x9aa0a0, M_CORRUGATE, .6f));
      }
      m.st = S(0x9aa0a0, M_METAL, .5f, 0, .5f);
      for (int i = 0; i < 3; i++) {
        float a = r.r(x0 + 2, x1 - 2), b = r.r(z0 + 2, z1 - 2);
        m.cyl({a, y, b}, {a, y + 1.1f, b}, .3f, .3f, 10);
        m.cyl({a, y + 1.1f, b}, {a, y + 1.4f, b}, .45f, .45f, 10);
      }
    }

    // ---- arches ----
    static vec2 arcAt(float s, float hw, float rise,
                      bool pointed) {  // the curve of an arch from its left springing (s = 0) to the right one, seen from the middle of the springing line
      if (!pointed) {
        float a = PI * (1 - s);
        return {cosf(a) * hw, sinf(a) * rise};
      }
      float R = (hw * hw + rise * rise) / (2 * hw), am = asinf(std::min(1.f, rise / R)), a = am * (s < .5f ? s * 2 : 2 - s * 2);
      return {(s < .5f ? -1.f : 1.f) * (hw - R + R * cosf(a)), R * sinf(a)};
    }
    struct Arch {
      float cx, hw, sill, spring, rise;
      bool pointed = false;
    };
    // Wall panel with an arched hole in it and the reveal going t deep.
    void arched(MB &w, float x0, float x1, float y0, float y1, Arch a, float t, Finish f, Finish in) {
      int n = nr ? 14 : 6;
      w.st = f;
      w.quad({x0, y0, 0}, {a.cx - a.hw, y0, 0}, {a.cx - a.hw, y1, 0}, {x0, y1, 0});
      w.quad({a.cx + a.hw, y0, 0}, {x1, y0, 0}, {x1, y1, 0}, {a.cx + a.hw, y1, 0});
      if (a.sill > y0) w.quad({a.cx - a.hw, y0, 0}, {a.cx + a.hw, y0, 0}, {a.cx + a.hw, a.sill, 0}, {a.cx - a.hw, a.sill, 0});
      for (int i = 0; i < n; i++) {
        vec2 p = arcAt((float)i / n, a.hw, a.rise, a.pointed), q = arcAt((i + 1.f) / n, a.hw, a.rise, a.pointed);
        w.st = f;
        w.quad({a.cx + p.x, a.spring + p.y, 0}, {a.cx + q.x, a.spring + q.y, 0}, {a.cx + q.x, y1, 0}, {a.cx + p.x, y1, 0});
        if (t > 0) {
          w.st = in;
          w.quad({a.cx + q.x, a.spring + q.y, 0}, {a.cx + p.x, a.spring + p.y, 0}, {a.cx + p.x, a.spring + p.y, -t}, {a.cx + q.x, a.spring + q.y, -t});
        }
      }
      if (t > 0) {
        w.st = in;
        for (float s : {-1.f, 1.f}) {
          float x = a.cx + s * a.hw;
          w.quad({x, a.sill, s < 0 ? -t : 0}, {x, a.sill, s < 0 ? 0 : -t}, {x, a.spring, s < 0 ? 0 : -t}, {x, a.spring, s < 0 ? -t : 0});
        }
        if (a.sill > y0 + .01f) w.quad({a.cx - a.hw, a.sill, 0}, {a.cx + a.hw, a.sill, 0}, {a.cx + a.hw, a.sill, -t}, {a.cx - a.hw, a.sill, -t});
      }
    }
    // The pane in an arch at depth z. uv spans the opening when given, else metres.
    void pane(MB &w, Arch a, float z, Finish f, const vec4 *uv = nullptr, float u0 = 0) {
      int n = nr ? 14 : 6;
      w.st = f;
      float H = a.spring + a.rise - a.sill;
      for (int i = 0; i < n; i++) {
        vec2 p = arcAt((float)i / n, a.hw, a.rise, a.pointed), q = arcAt((i + 1.f) / n, a.hw, a.rise, a.pointed);
        vec3 v[4] = {{a.cx + p.x, a.sill, z}, {a.cx + q.x, a.sill, z}, {a.cx + q.x, a.spring + q.y, z}, {a.cx + p.x, a.spring + p.y, z}};
        uint32_t b = 0;
        for (int j = 0; j < 4; j++) {
          float s = (v[j].x - a.cx + a.hw) / (2 * a.hw), t = (v[j].y - a.sill) / H;
          uint32_t id = w.vert(v[j], {0, 0, 1}, uv ? vec2{lerp(uv->x, uv->z, s), lerp(uv->y, uv->w, t)} : vec2{u0 + v[j].x, v[j].y});
          if (!j) b = id;
        }
        w.tri(b, b + 1, b + 2);
        w.tri(b, b + 2, b + 3);
      }
    }
    // Moulding of width b and depth d round an arch and down its jambs.
    void archTrim(MB &w, Arch a, float b, float d, Finish f, bool jambs = true) {
      if (!nr) return;
      const int n = 14;
      w.st = f;
      for (int i = 0; i < n; i++) {
        vec2 p = arcAt((float)i / n, a.hw, a.rise, a.pointed), q = arcAt((i + 1.f) / n, a.hw, a.rise, a.pointed),
             P = arcAt((float)i / n, a.hw + b, a.rise + b, a.pointed), Q = arcAt((i + 1.f) / n, a.hw + b, a.rise + b, a.pointed);
        auto v = [&](vec2 e, float z) { return vec3{a.cx + e.x, a.spring + e.y, z}; };
        w.quad(v(p, d), v(q, d), v(Q, d), v(P, d));
        w.quad(v(P, d), v(Q, d), v(Q, 0), v(P, 0));
        w.quad(v(q, d), v(p, d), v(p, 0), v(q, 0));
      }
      if (jambs)
        for (float s : {-1.f, 1.f})
          w.bbox({std::min(a.cx + s * a.hw, a.cx + s * (a.hw + b)), a.sill, 0}, {std::max(a.cx + s * a.hw, a.cx + s * (a.hw + b)), a.spring, d}, 16);
    }

    // ---- classical parts ----
    void column(vec3 p, float h, float r, Finish f, bool fluted = false) {
      m.st = f;
      if (!nr) {
        m.cyl(p, p + vec3{0, h, 0}, r, r * .88f, 6, false);
        return;
      }
      m.box(p + vec3{0, r * .2f, 0}, {r * 1.4f, r * .2f, r * 1.4f}, 4);
      m.cyl(p + vec3{0, r * .4f, 0}, p + vec3{0, r * .8f, 0}, r * 1.3f, r * 1.08f, 16, false);
      float y0 = r * .8f, y1 = h - r * 1.5f;
      int seg = fluted ? 24 : 16;
      if (!fluted)
        m.cyl(p + vec3{0, y0, 0}, p + vec3{0, y1, 0}, r, r * .86f, seg, false);
      else {
        for (int i = 0; i < seg; i++) {
          float a = TAU * i / seg, b = TAU * (i + 1) / seg, c = (a + b) * .5f;
          auto v = [&](float t, float q, float y) { return p + vec3{cosf(t) * q, y, sinf(t) * q}; };
          m.quad(v(c, r * .92f, y0), v(a, r, y0), v(a, r * .87f, y1), v(c, r * .80f, y1));
          m.quad(v(b, r, y0), v(c, r * .92f, y0), v(c, r * .80f, y1), v(b, r * .87f, y1));
        }
      }
      m.cyl(p + vec3{0, y1, 0}, p + vec3{0, h - r * .35f, 0}, r * .88f, r * 1.3f, 16, false);
      m.box(p + vec3{0, h - r * .18f, 0}, {r * 1.4f, r * .18f, r * 1.4f});
      if (fluted)
        for (int i = 0; i < 8; i++) {
          float a = TAU * i / 8 + .39f;
          m.ball(p + vec3{cosf(a) * r * 1.12f, h - r * .72f, sinf(a) * r * 1.12f}, {r * .26f, r * .34f, r * .26f}, 6, 4);
        }
    }
    void balustrade(vec3 a, vec3 b, float h, Finish f, bool solid = true, const char *name = nullptr) {
      vec3 d = b - a;
      float L = len(d);
      d = d / L;
      float yaw = atan2f(d.z, d.x);
      MB w = k.mb();
      w.X = mTrans(a) * mQuat(qbasis(d, {0, 1, 0}));
      w.st = f;
      w.bbox({0, h - .16f, -.17f}, {L, h, .17f}, 4);
      w.bbox({0, 0, -.15f}, {L, .14f, .15f}, 4);
      if (nr) {
        int np = std::max(1, (int)(L / 4.2f));
        for (int i = 0; i <= np; i++) {
          float x = clampf(L * i / np, .2f, L - .2f);
          w.bbox({x - .2f, 0, -.2f}, {x + .2f, h + .06f, .2f}, 4);
        }
        int nb = (int)(L / .42f);
        for (int i = 0; i < nb; i++) {
          float x = (i + .5f) * L / nb;
          w.cyl({x, .14f, 0}, {x, h * .45f, 0}, .06f, .10f, 5, false);
          w.cyl({x, h * .45f, 0}, {x, h - .16f, 0}, .10f, .05f, 5, false);
        }
        if (solid) {
          vec3 c = (a + b) * .5f;
          float lo = std::min(a.y, b.y), hi = std::max(a.y, b.y);
          k.solid(SOL_BOX, c, {L * .5f, 0, .18f}, yaw, lo - .1f, hi + h, hi + h, SF_CONCRETE, true);
        }
        if (name) k.rail({a + vec3{0, h, 0}, b + vec3{0, h, 0}}, SF_CONCRETE, name);
      } else {
        w.st = S(f.col * .7f, f.mat, .9f, 0, f.param);
        w.quad({0, .14f, 0}, {L, .14f, 0}, {L, h - .16f, 0}, {0, h - .16f, 0});
      }
    }
    // Flight of steps climbing along `yaw` from its foot. hub: hubba ledges down both sides, rl: handrails between them.
    void stairs(vec3 foot, float yaw, float w, int n, float rise, float run, Finish f, int hub = 0, int rl = 0) {
      MB q = k.mb();
      q.X = mAt(foot, yaw);
      float L = n * run, H = n * rise;
      vec3 d = yawDir(yaw), s{-d.z, 0, d.x};
      if (!nr) {
        q.st = f;
        q.quad({0, 0, w * .5f}, {0, 0, -w * .5f}, {L, H, -w * .5f}, {L, H, w * .5f});
        for (float e : {-1.f, 1.f}) {
          uint32_t i = q.vert({0, 0, e * w * .5f}, {0, 0, e}, {0, 0});
          q.vert({L, 0, e * w * .5f}, {0, 0, e}, {L, 0});
          q.vert({L, H, e * w * .5f}, {0, 0, e}, {L, H});
          q.tri(i, i + 1, i + 2);
        }
        return;
      }
      for (int i = 0; i < n; i++) {
        float x = i * run, y = (i + 1) * rise;
        q.st = f;
        q.bbox({x, 0, -w * .5f}, {x + run, y - .045f, w * .5f}, 2 | 4 | 8);
        q.st = S(f.col * 1.08f, f.mat, f.rough, 0, 1);
        q.bbox({x - .025f, y - .045f, -w * .5f}, {x + run, y, w * .5f}, 2 | 4);
        vec3 c = foot + d * (x + run * .5f);
        k.solid(SOL_BOX, c, {run * .5f, 0, w * .5f}, yaw, foot.y - .02f, foot.y + y, foot.y + y, SF_CONCRETE);
      }
      if (hub)
        for (float e : {-1.f, 1.f}) hubba(foot + s * (e * (w * .5f + .26f)) - d * .15f, yaw, L + .5f, .40f, H + .42f, .26f, f);
      for (int i = 0; i < rl; i++) {
        vec3 o = foot + s * (rl == 1 ? 0 : lerp(-w * .5f + 1.2f, w * .5f - 1.2f, (float)i / (rl - 1)));
        k.pipeRail(o + d * (L + .25f) + vec3{0, H + .72f, 0}, o - d * .25f + vec3{0, .70f, 0}, .032f, steel(), "Handrail", 1.5f);
      }
    }
    // Sloped ledge down the side of a flight: from height y0 at the foot to y1 at the top.
    void hubba(vec3 foot, float yaw, float L, float y0, float y1, float hw, Finish f) {
      MB q = k.mb();
      q.X = mAt(foot, yaw);
      q.st = f;
      q.quad({0, 0, hw}, {L, 0, hw}, {L, y1, hw}, {0, y0, hw});
      q.quad({L, 0, -hw}, {0, 0, -hw}, {0, y0, -hw}, {L, y1, -hw});
      q.quad({0, 0, -hw}, {0, 0, hw}, {0, y0, hw}, {0, y0, -hw});
      q.quad({L, 0, hw}, {L, 0, -hw}, {L, y1, -hw}, {L, y1, hw});
      q.st = S(f.col * 1.1f, M_STONE, .5f, 0, 1);
      q.quad({-.03f, y0 + .01f, hw + .03f}, {L, y1 + .01f, hw + .03f}, {L, y1 + .01f, -hw - .03f}, {-.03f, y0 + .01f, -hw - .03f});
      if (!nr) return;
      vec3 d = yawDir(yaw), s{-d.z, 0, d.x};
      k.solid(SOL_WEDGE, foot + d * (L * .5f), {L * .5f, 0, hw}, yaw, foot.y - .02f, foot.y + y0, foot.y + y1, SF_CONCRETE, true);
      for (float e : {-1.f, 1.f})
        k.rail({foot + s * (e * hw) + d * L + vec3{0, y1 + .01f, 0}, foot + s * (e * hw) + vec3{0, y0 + .01f, 0}}, SF_CONCRETE, "Hubba Ledge");
    }
    // Ramp or sloped pavement rising along yaw.
    void slope(vec3 foot, float yaw, float L, float w, float h, Finish f, int surf = SF_CONCRETE, bool sides = true) {
      MB q = k.mb();
      q.X = mAt(foot, yaw);
      q.st = f;
      q.quad({0, 0, w * .5f}, {L, h, w * .5f}, {L, h, -w * .5f}, {0, 0, -w * .5f});
      q.st = S(0x9a9082, M_STONE, .85f, 0, 1);
      if (sides)
        for (float e : {-1.f, 1.f}) {
          uint32_t i = q.vert({0, 0, e * w * .5f}, {0, 0, e}, {0, 0});
          q.vert({L, 0, e * w * .5f}, {0, 0, e}, {L, 0});
          q.vert({L, h, e * w * .5f}, {0, 0, e}, {L, h});
          q.tri(i, i + 1, i + 2);
        }
      if (nr) k.solid(SOL_WEDGE, foot + yawDir(yaw) * (L * .5f), {L * .5f, 0, w * .5f}, yaw, foot.y - .02f, foot.y, foot.y + h, surf);
    }
    void ledge(vec3 lo, vec3 hi, const char *name, unsigned c = 0x6a6560) {
      if (nr)
        k.ledge(lo, hi, granite(c), SF_CONCRETE, name, S(rgb(c) * 1.3f, M_STONE, .35f, 0, 1), false);
      else
        box(lo, hi, granite(c), -1, false, 4);
    }
    // Stone trough of clipped hedge or autumn flowers whose rim can be ground.
    void bed(vec3 lo, vec3 hi, const char *name, int seed, float flower = .35f, float hedge = .35f, unsigned c = 0xa89f8e) {
      if (!nr) {
        box(lo, hi, lime(), -1, false, 4);
        box({lo.x + .3f, hi.y, lo.z + .3f}, {hi.x - .3f, hi.y + hedge, hi.z - .3f}, S(flower > .2f ? 0x8a6a2c : 0x3f5426, M_LEAF, .9f, 0, 1), -1, false, 4);
        return;
      }
      k.ledge(lo, hi, S(c, M_STONE, .7f, 0, .7f), SF_CONCRETE, name, S(rgb(c) * 1.12f, M_STONE, .5f, 0, 1), false);
      Rng r(seed);
      m.st = S(0x3b2c20, M_ROOF);
      m.bbox({lo.x + .3f, hi.y - .02f, lo.z + .3f}, {hi.x - .3f, hi.y + .02f, hi.z - .3f}, 4);
      vec3 c2 = (lo + hi) * .5f, h{(hi.x - lo.x) * .5f - .35f, hedge * .5f, (hi.z - lo.z) * .5f - .35f};
      int n = std::min(1300, (int)(h.x * h.z * 84) + 30);
      for (int i = 0; i < n; i++) {
        vec3 p{c2.x + r.r(-h.x, h.x), hi.y + r.r(.02f, hedge), c2.z + r.r(-h.z, h.z)}, nn = norm(r.dir() + vec3{0, 1.3f, 0}), u = norm(cross(nn, r.dir())),
                                                                                       w = cross(nn, u);
        float s = r.r(.070f, .125f);
        static const unsigned fc[] = {0xc8501f, 0xe0a22a, 0x8a2a2a, 0xd8b23a, 0xb06a2a};
        m.st = S(r.chance(flower) ? rgb(fc[(unsigned)(seed + r.i(3)) % 5]) * r.r(.8f, 1.1f) : rgb(0x47632a) * r.r(.7f, 1.25f), M_LEAF);
        m.quadUV(p - u * s - w * s, p + u * s - w * s, p + u * s + w * s, p - u * s + w * s, {0, 0, 1, 1});
      }
    }
    // ---- street level of a tower ----
    // Glass front with metal frame, doors and a canopy: height h along a..b.
    void lobby(vec2 a, vec2 b, float y, float h, Finish frame, int seed = 0, bool canopy = true) {
      float L = len(b - a);
      MB w = fr(a, b, y);
      if (!nr) {
        w.st = curtain(0x3a3630, 1);
        w.quadUV({0, 0, .05f}, {L, 0, .05f}, {L, h, .05f}, {0, h, .05f}, {0, 0, L, h});
        w.st = frame;
        w.bbox({0, h - .4f, 0}, {L, h, .3f}, 16);
        return;
      }
      const float D = 5.5f, H = h - .5f;
      w.st = S(0xb8b0a0, M_STONE, .25f, .03f, .9f);
      w.quad({0, .03f, 0}, {L, .03f, 0}, {L, .03f, -D}, {0, .03f, -D});
      w.st = S(seed & 1 ? 0xa8845a : 0xc4b89e, M_STONE, .4f, .06f, 1);
      w.quad({0, 0, -D}, {L, 0, -D}, {L, H, -D}, {0, H, -D});
      w.quad({0, 0, -D}, {0, 0, 0}, {0, H, 0}, {0, H, -D});
      w.quad({L, 0, 0}, {L, 0, -D}, {L, H, -D}, {L, H, 0});
      w.st = S(0xe8e0cc, M_PLAIN, .8f, .08f);
      w.quad({0, H, 0}, {L, H, 0}, {L, H, -D}, {0, H, -D});  // a marble hall with lifts, a desk and hanging lamps behind the glass
      int nl = std::max(2, (int)(L / 4.4f));
      for (int i = 0; i < nl; i++) {
        float x = L * (i + .5f) / nl;
        decal(w, {x - 1.0f, .03f, -D + .05f}, {2.0f, 0, 0}, {0, 2.8f, 0}, tEntry, .05f);
        w.st = lit(0xffe2b0, .30f);
        w.box({x, H - .5f, -2.6f}, {.5f, .10f, .5f});
        w.st = frame;
        w.cyl({x, H - .4f, -2.6f}, {x, H, -2.6f}, .02f, .02f, 4, false);
        if (i & 1) {
          w.st = S(0x5a4630, M_STONE, .4f, .02f, 1);
          w.bbox({x - 1.2f, 0, -3.9f}, {x + 1.2f, 1.1f, -3.2f}, 4);
        }
      }
      MB pn(&k.glass);
      pn.X = w.X;
      pn.st = S(0x6a7c78, M_PANE, .08f);
      pn.quad({0, .1f, .08f}, {L, .1f, .08f}, {L, H, .08f}, {0, H, .08f});
      w.st = frame;
      int n = std::max(2, (int)roundf(L / 2.1f));
      for (int i = 0; i <= n; i++) {
        float x = clampf(L * i / n, .06f, L - .06f);
        w.bbox({x - .05f, 0, .05f}, {x + .05f, h, .2f}, 16 | 12);
      }
      w.bbox({0, 2.5f, .05f}, {L, 2.62f, .16f}, 16 | 3);
      w.bbox({0, h - .5f, 0}, {L, h, .4f}, 16);
      w.bbox({0, 0, .05f}, {L, .16f, .12f}, 16 | 3);
      float cx = L * .5f;
      for (int i = -1; i <= 1; i++) {
        vec3 c{cx + i * 2.6f, 0, .55f};
        w.st = frame;
        w.cyl(c + vec3{0, 2.35f, 0}, c + vec3{0, 2.6f, 0}, 1.02f, 1.02f, 18);
        for (int j = 0; j < 4; j++) {
          float t = PI * j / 4 + .4f;
          vec3 e{cosf(t) * .95f, 0, sinf(t) * .95f};
          w.quad(c - e + vec3{0, .1f, 0}, c + e + vec3{0, .1f, 0}, c + e + vec3{0, .2f, 0}, c - e + vec3{0, .2f, 0});
        }
        MB g(&k.glass);
        g.X = w.X;
        g.st = S(0x6a7c78, M_PANE, .08f);
        for (int j = 0; j < 10; j++) {
          float t0 = TAU * j / 10, t1 = TAU * (j + 1) / 10;
          if (j == 2 || j == 7) continue;
          g.quad(c + vec3{cosf(t0), .1f, sinf(t0)}, c + vec3{cosf(t1), .1f, sinf(t1)}, c + vec3{cosf(t1), 2.35f, sinf(t1)},
                 c + vec3{cosf(t0), 2.35f, sinf(t0)});
        }
      }
      if (canopy) {
        w.st = frame;
        w.bbox({cx - 4.6f, 3.0f, .1f}, {cx + 4.6f, 3.3f, 3.6f});
        w.st = lit(0xffe2b0, .25f);
        for (int i = 0; i < 5; i++) w.box({cx - 3.6f + i * 1.8f, 2.98f, 1.8f}, {.3f, .02f, .3f});
      }
    }
    // A row of shops along a..b with party piers between them; far away just dark glass under a coloured band.
    void shopRow(vec2 a, vec2 b, float y, float h, unsigned trim, int seed, int open = 0) {  // open: 1 another row turns the corner at a, 2 at b
      float L = len(b - a);
      MB w = fr(a, b, y);
      Rng r(seed);
      int n = std::max(1, (int)roundf(L / 7.2f));
      if (!nr) {
        for (int i = 0; i < n; i++) {
          w.st = S(0x23272a, M_PLAIN, .3f);
          float x0 = L * i / n, x1 = L * (i + 1) / n;
          w.quad({x0, 0, 0}, {x1, 0, 0}, {x1, 3.05f, 0}, {x0, 3.05f, 0});
          w.st = S(shops()[(seed + i * 5) % shops().size()].bg, M_PLAIN, .6f);
          w.quad({x0, 3.05f, .05f}, {x1, 3.05f, .05f}, {x1, 4, .05f}, {x0, 4, .05f});
        }
        w.st = S(trim, M_STONE, .8f, 0, .5f);
        w.quad({0, 4, 0}, {L, 4, 0}, {L, h, 0}, {0, h, 0});
        return;
      }
      for (int i = 0; i < n; i++)
        k.storefront(w, L * i / n, L / n, (seed + i * 5) % (int)shops().size(), h, trim, r, false, (i ? 0 : open & 1) | (i < n - 1 ? 0 : open & 2));
      m.st = S(trim, M_STONE, .8f, 0, .5f);
      w.st = m.st;
      w.bbox({0, h - .12f, -.35f}, {L, h + .1f, .2f}, 16);
    }

    // ---- sculpture ----
    // A stone or metal person: joints in metres for a 1.8 m figure. up-raised arms, a seat or a stride are all just joints.
    struct Pose {
      vec3 hip, chest, head, lh, le, rh, re, lk, lf, rk, rf;
    };  // hips, chest, head; left and right hand, elbow, knee, foot (left is -z)
    void figure(vec3 at, float yaw, float s, Finish f, const Pose &o, bool robe = false) {
      MB q = k.mb();
      q.X = mAt(at, yaw);
      q.st = f;
      int sg = nr ? 9 : 5;
      auto P = [&](vec3 v) { return v * s; };
      auto limb = [&](vec3 a, vec3 b, float r0, float r1) {
        q.cyl(P(a), P(b), r0 * s, r1 * s, sg, false);
        if (nr) q.ball(P(b), {r1 * s, r1 * s, r1 * s}, sg, 5);
      };
      vec3 z{0, 0, 1};
      vec3 up = norm(o.chest - o.hip);
      limb(o.hip - up * .08f, o.hip + (o.chest - o.hip) * .55f, .16f, .15f);
      limb(o.hip + (o.chest - o.hip) * .5f, o.chest + up * .06f, .15f, .20f);
      for (float e : {-1.f, 1.f}) {
        vec3 sh = o.chest + up * .05f + z * (e * .21f), el = e < 0 ? o.le : o.re, ha = e < 0 ? o.lh : o.rh, hp = o.hip + z * (e * .10f),
             kn = e < 0 ? o.lk : o.rk, ft = e < 0 ? o.lf : o.rf;
        limb(sh, el, .075f, .055f);
        limb(el, ha, .055f, .040f);
        limb(hp, kn, .11f, .07f);
        limb(kn, ft, .07f, .045f);
        if (nr) q.ball(P(ft + vec3{.07f, 0, 0}), {.13f * s, .04f * s, .05f * s}, 7, 4);
      }
      limb(o.chest + up * .10f, lerp(o.chest + up * .1f, o.head, .6f), .065f, .06f);
      q.ball(P(o.head), {.115f * s, .15f * s, .105f * s}, sg + 2, nr ? 7 : 4);
      if (robe) {
        vec3 a = o.hip + up * .1f, b = (o.lf + o.rf) * .5f;
        q.cyl(P(a), P(lerp(a, b, .55f)), .19f * s, .24f * s, sg + 3, false);
        q.cyl(P(lerp(a, b, .55f)), P(b), .24f * s, .34f * s, sg + 3, false);
      }
    }
    static Pose standing() {
      return {{0, .95f, 0},         {.02f, 1.35f, 0},    {.05f, 1.68f, 0}, {.10f, .92f, -.36f}, {-.02f, 1.12f, -.34f}, {.10f, .92f, .36f},
              {-.02f, 1.12f, .34f}, {.05f, .50f, -.12f}, {0, .05f, -.13f}, {.10f, .50f, .14f},  {.02f, .05f, .17f}};
    }
    static Pose seated() {
      return {{0, .50f, 0},       {.02f, .92f, 0},     {.06f, 1.26f, 0},    {.40f, .62f, -.26f}, {.08f, .70f, -.36f}, {.40f, .62f, .26f},
              {.08f, .70f, .36f}, {.48f, .52f, -.16f}, {.50f, .05f, -.18f}, {.48f, .52f, .16f},  {.62f, .05f, .2f}};
    }
    // Horse at a walk, forward +x.
    void horse(vec3 at, float yaw, float s, Finish f) {
      MB q = k.mb();
      q.X = mAt(at, yaw);
      vec3 c = f.col;
      auto R = [&](vec3 p, float a, float b, vec3 ax = {0, 1, 0}) { return Ring{p * s, ax * (a * s), vec3{0, 0, 1} * (b * s), c, f.mat, f.rough}; };
      int sg = nr ? 12 : 6;
      q.st = f;
      Ring body[] = {R({-.85f, 1.35f, 0}, .10f, .08f), R({-.70f, 1.36f, 0}, .30f, .26f), R({-.3f, 1.30f, 0}, .33f, .29f),
                     R({.2f, 1.30f, 0}, .31f, .27f),   R({.55f, 1.36f, 0}, .33f, .24f),  R({.74f, 1.42f, 0}, .20f, .15f)};
      q.loft(body, 6, sg);
      vec3 na = norm(vec3{-.6f, .8f, 0});
      Ring neck[] = {R({.52f, 1.45f, 0}, .27f, .16f, na), R({.78f, 1.80f, 0}, .19f, .11f, na), R({.94f, 2.06f, 0}, .13f, .08f, na)};
      q.loft(neck, 3, sg);
      vec3 ha = norm(vec3{.45f, .9f, 0});
      Ring head[] = {R({.86f, 2.14f, 0}, .13f, .09f, ha), R({1.05f, 2.02f, 0}, .13f, .09f, ha), R({1.32f, 1.80f, 0}, .07f, .06f, ha)};
      q.loft(head, 3, sg);
      auto leg = [&](vec3 a, vec3 b, vec3 d) {
        q.st = f;
        q.cyl(a * s, b * s, .12f * s, .06f * s, nr ? 8 : 4, false);
        q.cyl(b * s, d * s, .055f * s, .045f * s, nr ? 8 : 4, false);
        q.cyl(d * s, (d + vec3{.05f, -.08f, 0}) * s, .05f * s, .07f * s, nr ? 8 : 4);
      };
      leg({.5f, 1.15f, -.13f}, {.78f, .86f, -.13f}, {.66f, .50f, -.13f});
      leg({.45f, 1.15f, .13f}, {.48f, .62f, .13f}, {.46f, .09f, .13f});
      leg({-.62f, 1.2f, -.14f}, {-.55f, .66f, -.14f}, {-.68f, .09f, -.14f});
      leg({-.6f, 1.2f, .14f}, {-.82f, .68f, .14f}, {-1.0f, .10f, .14f});
      q.cyl(vec3{-.86f, 1.45f, 0} * s, vec3{-1.12f, .95f, 0} * s, .07f * s, .03f * s, 6);
    }
    void flag(vec3 p, float h, vec4 uv, float yaw, float w = 1.9f) {  // pole with a cloth caught in the wind
      m.st = S(0xc8ccd0, M_METAL, .3f, 0, .9f);
      m.cyl(p, p + vec3{0, h, 0}, nr ? .06f : .09f, .035f, nr ? 8 : 4, false);
      if (nr) {
        m.st = gold();
        m.ball(p + vec3{0, h + .08f, 0}, {.11f, .11f, .11f}, 8, 5);
      }
      vec3 d = yawDir(yaw), s{-d.z, 0, d.x};
      float fh = w * .62f;
      m.st = S({1, 1, 1}, M_SIGN, .8f);
      patch(
          m, nr ? 9 : 2, nr ? 2 : 1,
          [&](float u, float v) {
            return p + vec3{0, h - fh * (1 - v) - .1f - .22f * u * u * w, 0} + d * (u * w * .96f + .04f) + s * (.13f * sinf(u * 8 + p.x + p.z) * u);
          },
          uv);
    }
    // Four-sided street clock, lantern post, bollards.
    void lantern(vec3 p, float h = 3.7f) {  // park lamp post: fluted iron with a glass bell
      m.st = S(0x1f2a26, M_METAL, .5f, 0, .2f);
      if (!nr) {
        m.cyl(p, p + vec3{0, h - .5f, 0}, .09f, .06f, 3, false);
        m.st = lit(0xffe6b8, .35f);
        m.cyl(p + vec3{0, h - .5f, 0}, p + vec3{0, h, 0}, .13f, .19f, 4, false);
        return;
      }
      const int sg = 8;
      m.cyl(p, p + vec3{0, .55f, 0}, .19f, .12f, sg, false);
      m.cyl(p + vec3{0, .55f, 0}, p + vec3{0, h - .65f, 0}, .065f, .05f, sg, false);
      m.cyl(p + vec3{0, h - .65f, 0}, p + vec3{0, h - .5f, 0}, .06f, .15f, sg, false);
      m.st = lit(0xffe6b8, .35f);
      m.cyl(p + vec3{0, h - .5f, 0}, p + vec3{0, h - .08f, 0}, .13f, .19f, sg, false);
      m.st = S(0x1f2a26, M_METAL, .5f, 0, .2f);
      m.cyl(p + vec3{0, h - .08f, 0}, p + vec3{0, h + .12f, 0}, .22f, .06f, sg);
      k.solid(SOL_CYL, p, {.1f, 0, .1f}, 0, p.y - .3f, p.y + h, p.y + h, SF_METAL, true);
      k.emit.push_back({5, p + vec3{0, h - .3f, 0}});
    }
    // Basin of water with a rim that grinds. Water is solid: it is ankle deep.
    void pool(vec3 lo, vec3 hi, const char *name, unsigned c = 0x6a6560, float rim = .45f) {
      box({lo.x, lo.y, lo.z}, {hi.x, hi.y, lo.z + rim}, granite(c), SF_CONCRETE, true, 4);
      box({lo.x, lo.y, hi.z - rim}, {hi.x, hi.y, hi.z}, granite(c), SF_CONCRETE, true, 4);
      box({lo.x, lo.y, lo.z + rim}, {lo.x + rim, hi.y, hi.z - rim}, granite(c), SF_CONCRETE, true, 4);
      box({hi.x - rim, lo.y, lo.z + rim}, {hi.x, hi.y, hi.z - rim}, granite(c), SF_CONCRETE, true, 4);
      m.st = S(0x2a6a70, M_WATER, .05f, 0, .3f);
      float y = hi.y - .1f;
      m.quad({lo.x + rim, y, hi.z - rim}, {hi.x - rim, y, hi.z - rim}, {hi.x - rim, y, lo.z + rim}, {lo.x + rim, y, lo.z + rim});
      if (nr)
        for (auto &e : {std::pair<vec3, vec3>{{lo.x, hi.y, lo.z}, {hi.x, hi.y, lo.z}},
                        {{lo.x, hi.y, hi.z}, {hi.x, hi.y, hi.z}},
                        {{lo.x, hi.y, lo.z}, {lo.x, hi.y, hi.z}},
                        {{hi.x, hi.y, lo.z}, {hi.x, hi.y, hi.z}}})
          k.rail({e.first, e.second}, SF_CONCRETE, name);
    }
    void jet(vec3 p) {
      if (nr) k.emit.push_back({4, p});
    }  // fountain plume
    void cyl(vec3 a, float h, float r0, float r1, int seg, Finish f, int surf = -1, bool caps = true) {
      m.st = f;
      m.cyl(a, a + vec3{0, h, 0}, r0, r1, nr ? seg : std::max(6, seg / 3), caps);
      if (surf >= 0 && nr) k.solid(SOL_CYL, a, {std::max(r0, r1), 0, std::max(r0, r1)}, 0, a.y - .05f, a.y + h, a.y + h, surf, h < 1.2f);
    }
    // Hipped roof over a rectangle, with an optional flat deck of half size (fx, fz) on top.
    void hip(float x0, float x1, float z0, float z1, float y0, float y1, float in, Finish f, float inz = -1) {
      if (inz < 0) inz = in;
      vec3 a[4] = {{x0, y0, z1}, {x1, y0, z1}, {x1, y0, z0}, {x0, y0, z0}},
           b[4] = {{x0 + in, y1, z1 - inz}, {x1 - in, y1, z1 - inz}, {x1 - in, y1, z0 + inz}, {x0 + in, y1, z0 + inz}};
      m.st = f;
      for (int i = 0; i < 4; i++) {
        int j = (i + 1) & 3;
        m.quad(a[i], a[j], b[j], b[i]);
      }
      if (x1 - x0 > 2 * in + .1f && z1 - z0 > 2 * inz + .1f) m.quad(b[0], b[1], b[2], b[3]);
    }
    void cone(const Poly &p, float y0, vec3 top, Finish f) {
      m.st = f;
      for (size_t i = 0; i < p.size(); i++) {
        vec3 a{p[i].x, y0, p[i].y}, b{p[(i + 1) % p.size()].x, y0, p[(i + 1) % p.size()].y}, n = norm(cross(b - a, top - a));
        uint32_t v = m.vert(a, n, {0, 0});
        m.vert(b, n, {len(b - a), 0});
        m.vert(top, n, {len(b - a) * .5f, len(top - a)});
        m.tri(v, v + 1, v + 2);
      }
    }

    // ---- ground ----
    // Roadway halves, sidewalks and kerb furniture of one of our blocks. The city builder's own street helpers do the paving, so the two always match.
    void street(const Block &b, bool trees = true) {
      k.roads(avX(b.i), avX(b.i + 1), stZ(b.n + 1), stZ(b.n));
      k.walks(b, nr);
      if (!nr) return;
      Rng r(b.id + 91);
      auto side = [&](vec2 p, vec2 q, vec2 in, float yaw) {
        float L = len(q - p);
        vec2 d = norm(q - p);
        int i = 0;
        for (float s = 9; s < L - 8; s += 12.5f, i++) {
          vec2 e = p + d * s + in * .6f;
          bool no = false;
          for (vec4 &q : keep) no |= e.x > q.x && e.x < q.y && e.y > q.z && e.y < q.w;
          if (no) continue;
          if (i % 2 == 0)
            k.prop(PR_LAMP, {e.x, C, e.y}, yaw);
          else if (trees)
            k.prop(PR_TREE_A + r.i(3), {e.x + in.x * .6f, C, e.y + in.y * .6f}, r.r(0, 6));
          vec2 g = e + d * 3.4f;
          int q2 = r.i(9);
          if (s < L - 14) {
            if (q2 == 0) k.prop(PR_HYDRANT, {g.x, C, g.y}, yaw);
            if (q2 == 1) k.prop(PR_TRASH, {g.x, C, g.y});
            if (q2 == 2) k.prop(PR_MAILBOX, {g.x, C, g.y}, yaw + PI);
            if (q2 == 3)
              for (int j = 0; j < 3; j++) k.prop(PR_NEWSBOX, {g.x + d.x * j * .56f, C, g.y + d.y * j * .56f}, yaw + PI);
            if (q2 == 4) k.prop(PR_PHONE, {g.x, C, g.y}, yaw);
          }
        }
      };
      side({b.x0, b.z1}, {b.x1, b.z1}, {0, -1}, PI / 2);
      side({b.x0, b.z0}, {b.x1, b.z0}, {0, 1}, -PI / 2);
      side({b.x0, b.z0}, {b.x0, b.z1}, {1, 0}, PI);
      side({b.x1, b.z0}, {b.x1, b.z1}, {-1, 0}, 0);
    }
    void paving(float x0, float x1, float z0, float z1, float y, Finish f) {
      m.st = f;
      m.quad({x0, y, z1}, {x1, y, z1}, {x1, y, z0}, {x0, y, z0});
    }
    void wheelRamp(vec3 p, float yaw, float L, float w, float h) {
      if (nr)
        k.kicker(p.x, p.z, yaw, L * .5f, w * .5f, h, p.y);
      else
        slope(p - yawDir(yaw) * (L * .5f), yaw, L, w, h, S(0xc49a62, M_PLY, .55f));
    }
    // An ordinary mid-block building: shops at the pavement, window walls above, cornice or parapet, roof clutter. shopSides: bit 0 south, 1 east, 2 north, 3
    // west.
    void plain(float x0, float x1, float z0, float z1, float h, unsigned col, int style, unsigned trim, int seed, int shopSides, float setAt = 0,
               float setBy = 0) {
      Poly p = rc(x0, x1, z0, z1);
      const float g = 5.1f;
      for (int i = 0; i < 4; i++) {
        vec2 a = p[i], b = p[(i + 1) & 3];
        if (shopSides >> i & 1)
          shopRow(a, b, C, g, trim, seed * 7 + i, (shopSides >> ((i + 3) & 3) & 1) | (shopSides >> ((i + 1) & 3) & 1) * 2);
        else
          wall(a, b, C, C + g, S(col, style == 7 || style == 0 ? M_BRICK : M_STONE, .9f, 0, .6f));
      }
      solidP(p, 0, C + g);
      float y1 = setAt > 0 ? C + g + roundf((setAt - g) / 3.4f) * 3.4f : C + g + roundf((h - g) / 3.4f) * 3.4f, v0 = 6.8f;
      Finish f = face(col, style), t = S(trim, M_STONE, .8f, 0, .5f);
      std::vector<Tier> ts = {{p, y1}};
      if (setAt > 0) ts.push_back({rc(x0 + setBy, x1 - setBy, z0 + setBy, z1 - setBy), C + g + roundf((h - g) / 3.4f) * 3.4f});
      tower(ts, C + g, f, t, seed, style == 3 ? 6.4f : 0, .7f, .3f, v0);
      if (style < 2 || style == 7) cornice(ts[0].p, ts[0].y1 - 1.0f, 1.4f, .7f, t);
      const Tier &q = ts.back();
      plant(q.p[0].x, q.p[1].x, q.p[2].y, q.p[0].y, q.y1, seed);
      if (nr && style < 2) k.waterTower({lerp(x0, x1, .8f), q.y1, lerp(z0, z1, .3f)}, .9f);
    }

    // ---- printed art: signs, reliefs, clocks, stained glass, flags. Two atlas pages ----
    static void paint() {
      auto disc = [](Paint &p, unsigned c, float x, float y, float r, float rx = 1) { p.disc(c, x, y, r * rx, r); };
      auto letters = [](Paint &p, const char *s, const char *f, float size, unsigned c, unsigned shade) {
        p.text(s, f, size, p.w * .5f + size * .035f, p.h * .5f - size * .035f, shade, p.w * .96f);
        p.text(s, f, size, p.w * .5f, p.h * .5f, c, p.w * .96f);
      };
      tHall = gAtlas.add(200, 980, [](Paint &p) {
        p.all(0x16161c);
        p.fill(0x7a1420, 8, 8, p.w - 16, p.h - 16);
        p.frame(0xf0b040, 12, 5);
        const char *s = "MUSIC HALL";
        for (int i = 0; i < 10; i++) {
          char c[2] = {s[i], 0};
          if (s[i] != ' ') {
            p.text(c, F_FUTURA, 116, 100, p.h - 64 - i * 95.f, 0xff5a3a, 150);
            p.text(c, F_FUTURA, 104, 100, p.h - 64 - i * 95.f, 0xfff0d8, 140);
          }
        }
      });
      for (int i = 0; i < 3; i++)
        tBan[i] = gAtlas.add(250, 780, [i](Paint &p) {
          static const unsigned bg[] = {0xd8301f, 0xf2c21a, 0x17181c};
          p.all(bg[i]);
          Rng r(31 + i);
          if (i == 0) {
            for (int j = 0; j < 9; j++) p.disc(j & 1 ? 0xffffff : 0x17181c, 125 + r.r(-50, 50), 500 + r.r(-150, 170), r.r(18, 60));
          }
          if (i == 1)
            for (int j = 0; j < 14; j++) p.fill(j % 3 ? 0x17181c : 0xd8301f, r.r(20, 180), 330 + j * 27.f, r.r(20, 60), 20);
          if (i == 2) {
            for (int j = 0; j < 7; j++) p.ring(j & 1 ? 0xf2c21a : 0x2f8fd0, 125, 540, 100 - j * 14.f, 8);
          }
          unsigned fg = i == 2 ? 0xffffff : i == 1 ? 0x17181c : 0xffffff;
          const char *a[] = {"DOTS", "STACKS", "ORBITS"}, *b[] = {"IVO LANG", "R. OKAFOR", "MIRA SOL"};
          p.text(a[i], F_FUTURA, 76, 125, 230, fg, 220);
          p.text(b[i], F_HELV, 34, 125, 165, fg, 220);
          p.text("THRU JAN 2003", F_HELV, 20, 125, 120, fg, 220);
          p.text("MUSEUM OF NEW ART", F_HELV, 19, 125, 46, fg, 220);
        });
      tDeco = gAtlas.add(470, 760, [](Paint &p) {  // black glass and nickel zigzag over the tower's doors
        p.all(0x101216);
        for (int j = 0; j < 9; j++)
          for (int i = 0; i < 6; i++) {
            float w = p.w / 6, x = i * w, y = j * p.h / 9, h = p.h / 9;
            p.poly((i + j) & 1 ? 0x2c3034 : 0x3a4046, {{x, y}, {x + w * .5f, y + h}, {x + w, y}});
          }
        for (int j = 0; j < 9; j++) {
          std::vector<vec2> z;
          for (int i = 0; i <= 12; i++) z.push_back({p.w * i / 12.f, j * p.h / 9 + (i & 1 ? p.h / 9 : 0)});
          for (int i = 0; i < 12; i++) p.line(0xc8ccd0, z[i].x, z[i].y, z[i + 1].x, z[i + 1].y, 5);
        }
        for (float x : {.33f, .67f}) p.fill(0xb8bcc2, p.w * x - 4, 0, 8, p.h);
        p.frame(0xd8dce0, 6, 12);
      });
      tDoor = gAtlas.add(330, 760, [](Paint &p) {  // bronze church doors, panels of little figures under pointed arches
        p.all(0x3a2c1c);
        for (int s = 0; s < 2; s++)
          for (int j = 0; j < 5; j++) {
            float x = 14 + s * 156.f, y = 20 + j * 146.f;
            p.fill(0x57432a, x, y, 146, 134);
            p.fill(0x2c2014, x + 10, y + 10, 126, 114);
            p.disc(0x7a6038, x + 73, y + 82, 15, 18);
            p.poly(0x7a6038, {{x + 44, y + 14}, {x + 102, y + 14}, {x + 88, y + 70}, {x + 58, y + 70}});
            p.line(0x9a7c48, x + 40, y + 58, x + 106, y + 58, 6);
            p.ring(0x9a7c48, x + 73, y + 84, 28, 3);
          }
        p.fill(0x14100a, 162, 0, 6, p.h);
        for (float x : {146.f, 184.f}) p.disc(0xc8a050, x, 330, 7);
      });
      tRelief = gAtlas.add(500, 500, [disc](Paint &p) {  // gilded relief: a bearded mason with compasses in a sunburst
        p.all(0xb8a888);
        for (int i = 0; i < 24; i++) {
          float a = PI * i / 24, b = PI * (i + .5f) / 24;
          p.poly(0xd8b45a, {{250, 60}, {250 + cosf(a) * 600, 60 + sinf(a) * 600}, {250 + cosf(b) * 600, 60 + sinf(b) * 600}}, .8f);
        }
        for (int i = 0; i < 9; i++) disc(p, i & 1 ? 0xf0e6d0 : 0x9ab0b4, 60 + i * 47.f, 70 + 12 * (i % 3), 44);
        disc(p, 0xc89a40, 250, 330, 62, .8f);
        p.poly(0xe8dcc0, {{205, 318}, {295, 318}, {276, 210}, {250, 180}, {224, 210}});
        p.poly(0xb8462a, {{160, 250}, {340, 250}, {300, 110}, {200, 110}});
        disc(p, 0xe0b890, 250, 335, 40, .8f);
        p.line(0xe0b890, 180, 250, 120, 150, 26);
        p.line(0xe0b890, 320, 250, 372, 150, 26);
        p.line(0xf0d070, 250, 190, 150, 70, 8);
        p.line(0xf0d070, 250, 190, 350, 70, 8);
        p.text("WISDOM AND KNOWLEDGE", F_COPPER, 22, 250, 24, 0x5a4a2a, 460);
      });
      tClock = gAtlas.add(500, 500, [disc](Paint &p) {
        disc(p, 0xc8a050, 250, 250, 248);
        disc(p, 0x3a5a78, 250, 250, 226);
        disc(p, 0xf4ecd4, 250, 250, 176);
        static const char *rn[] = {"XII", "I", "II", "III", "IV", "V", "VI", "VII", "VIII", "IX", "X", "XI"};
        for (int i = 0; i < 12; i++) {
          float a = PI / 2 - TAU * i / 12;
          p.text(rn[i], F_ROCK, 38, 250 + cosf(a) * 200, 250 + sinf(a) * 200, 0xf4ecd4, 60, 0, 0, 0, a - PI / 2);
        }
        for (int i = 0; i < 60; i++) {
          float a = TAU * i / 60;
          p.line(0x5a4a2a, 250 + cosf(a) * 164, 250 + sinf(a) * 164, 250 + cosf(a) * 172, 250 + sinf(a) * 172, i % 5 ? 2.f : 5.f);
        }
        for (int i = 0; i < 12; i++) {
          float a = TAU * i / 12;
          p.poly(i & 1 ? 0xe8a03a : 0xd8602a, {{250, 250},
                                               {250 + cosf(a - .13f) * 70, 250 + sinf(a - .13f) * 70},
                                               {250 + cosf(a) * 118, 250 + sinf(a) * 118},
                                               {250 + cosf(a + .13f) * 70, 250 + sinf(a + .13f) * 70}});
        }
        p.line(0x1a1a1e, 250, 250, 170, 296, 13);
        p.line(0x1a1a1e, 250, 250, 262, 398, 9);
        disc(p, 0x1a1a1e, 250, 250, 14);
      });
      tRose = gAtlas.add(500, 500, [disc](Paint &p) {
        static const unsigned g[] = {0x2a4aa8, 0x8a1f34, 0x2f6a4a, 0xc8902a, 0x4a2a7a};
        disc(p, 0x4a4742, 250, 250, 249);
        for (int i = 0; i < 24; i++) {
          float a = TAU * i / 24;
          disc(p, g[i % 5], 250 + cosf(a) * 212, 250 + sinf(a) * 212, 24);
        }
        for (int i = 0; i < 12; i++) {
          float a = TAU * i / 12 + .13f;
          vec2 c{250 + cosf(a) * 130, 250 + sinf(a) * 130}, d{cosf(a), sinf(a)}, n{-d.y, d.x};
          p.poly(g[(i * 2) % 5], {c - d * 74, c + n * 25, c + d * 52, c - n * 25});
          disc(p, g[(i + 1) % 5], c.x + d.x * 40, c.y + d.y * 40, 20);
        }
        disc(p, 0xc8902a, 250, 250, 44);
        disc(p, 0x2a4aa8, 250, 250, 32);
        star(p, 0xf0d070, 250, 250, 28, 6);
      });
      tLancet = gAtlas.add(130, 500, [disc](Paint &p) {
        p.all(0x3c3a36);
        static const unsigned g[] = {0x2a4aa8, 0x8a1f34, 0x2f6a4a, 0xc8902a, 0x4a2a7a, 0x2a7a9a};
        Rng r(9);
        for (int j = 0; j < 16; j++)
          for (int i = 0; i < 4; i++) {
            p.fill(g[r.i(6)], 9 + i * 29.f, 8 + j * 30.6f, 25, 26, r.r(.65f, 1));
          }
        p.fill(0x3c3a36, 62, 0, 6, 500);
        for (float y : {120.f, 250.f, 380.f}) disc(p, 0xe0b850, 65, y, 22);
      });
      tMosaic = gAtlas.add(330, 330, [disc](Paint &p) {
        disc(p, 0xd8d4c8, 165, 165, 164);
        for (int k = 0; k < 7; k++)
          for (int i = 0; i < 40; i++) {
            float a = TAU * (i + .5f * (k & 1)) / 40, r = 150 - k * 13.f;
            disc(p, (i + k) % 3 ? 0x5a6468 : 0x2a2e32, 165 + cosf(a) * r, 165 + sinf(a) * r, 5);
          }
        for (int i = 0; i < 16; i++) {
          float a = TAU * i / 16;
          p.line(0x2a2e32, 165 + cosf(a) * 62, 165 + sinf(a) * 62, 165 + cosf(a) * 80, 165 + sinf(a) * 80, 5);
        }
        disc(p, 0xeae6da, 165, 165, 58);
        p.text("DREAM", F_COPPER, 34, 165, 165, 0x2a2e32, 108);
      });
      tRink = gAtlas.add(1010, 470, [](Paint &p) {
        p.all(0xdce8ee);
        Rng r(5);
        for (int i = 0; i < 900; i++) {
          float x = r.r(0, p.w), y = r.r(0, p.h), a = r.r(0, 6.3f), l = r.r(8, 50);
          p.col(rgb(r.chance(.5f) ? 0xffffff : 0xb8ccd8), .5f);
          CGContextSetLineWidth(p.g, 1.4f);
          CGContextMoveToPoint(p.g, x, y);
          CGContextAddQuadCurveToPoint(p.g, x + cosf(a) * l, y + sinf(a) * l, x + cosf(a + .7f) * l * 1.6f, y + sinf(a + .7f) * l * 1.6f);
          CGContextStrokePath(p.g);
        }
        p.ring(0xc03a3a, p.w * .5f, p.h * .5f, 84, 7);
        p.disc(0x2a4a8a, p.w * .5f, p.h * .5f, 70);
        star(p, 0xf4f8fa, p.w * .5f, p.h * .5f, 60, 6, .38f);
        p.frame(0x5a88b0, 12, 6);
      });
      tEntry = gAtlas.add(330, 470, [](Paint &p) {
        p.all(0x4a3a24);
        p.fill(0x8a7040, 10, 10, 310, 450);
        for (int s = 0; s < 2; s++) {
          float x = 22 + s * 146.f;
          p.fill(0x1a1c1e, x, 24, 140, 330);
          p.fill(0x3a4a4c, x + 10, 90, 120, 254);
          p.fill(0x8a7040, x, 74, 140, 12);
          p.fill(0xe0c070, x + (s ? 14 : 112), 150, 12, 120);
          p.line(0x7a9096, x + 30, 120, x + 100, 320, 3);
        }
        for (int i = 0; i < 5; i++) p.ring(0xe0c070, 40 + i * 62.f, 408, 25, 5);
        p.frame(0xc8a050, 5, 8);
      });

      tMarq = gAtlas.add(1300, 140, [](Paint &p) {
        p.all(0x14141a);
        p.frame(0xf0b040, 6, 5);
        banded(p, "MERIDIAN MUSIC HALL", F_FUTURA, 104, 650, 70, 0xff8a3a, 0xffe8b0, 1240, 0);
      });
      tPlaque = gAtlas.add(640, 140, [letters](Paint &p) {
        p.all(0x20211f);
        p.frame(0xb89850, 8, 4);
        letters(p, "MERIDIAN CENTER", F_COPPER, 62, 0xe0c070, 0x0a0a0a);
      });
      tTerm = gAtlas.add(1300, 110, [letters](Paint &p) {
        p.all(0xb8ae98);
        letters(p, "GRAND  TERMINAL", F_COPPER, 100, 0x4a4438, 0xd8d0bc);
      });
      tLyra = gAtlas.add(640, 110, [letters](Paint &p) {
        p.all(0x1a3a34);
        letters(p, "LYRA HOUSE", F_FUTURA, 78, 0xd8e8e0, 0x0a1a18);
      });
      tTrans = gAtlas.add(1300, 170, [](Paint &p) {
        p.text("TRANSGLOBE", F_FUTURA, 168, 720, 85, 0xf4f6f8, 1130);
        p.disc(0x2a6ac8, 82, 85, 78);
        for (int i = -1; i < 2; i++) p.line(0xf4f6f8, 12, 85 + i * 42.f, 152, 85 + i * 42.f, 5);
        for (float r : {30.f, 76.f}) {
          p.col(rgb(0xf4f6f8));
          CGContextSetLineWidth(p.g, 5);
          CGContextStrokeEllipseInRect(p.g, CGRectMake(82 - r, 7, r * 2, 156));
        }
      });
      tMerid = gAtlas.add(640, 170, [](Paint &p) { p.text("MERIDIAN", F_FUTURA, 150, 320, 85, 0xff4a3a, 630); });
      tHotel = gAtlas.add(860, 120, [letters](Paint &p) {
        p.all(0xd8cfba);
        letters(p, "HOTEL  CHATEAU", F_COPPER, 92, 0xa8843a, 0x5a4a2a);
      });
      tConcert = gAtlas.add(860, 120, [letters](Paint &p) {
        p.all(0x9a5c3a);
        letters(p, "THE CONCERT HALL", F_COPPER, 84, 0xf0dcb0, 0x4a2414);
      });
      tLow = gAtlas.add(270, 120, [](Paint &p) {
        p.all(0xf2c21a);
        p.frame(0x17181c, 6, 6);
        p.text("CLEARANCE", F_COND, 34, 135, 88, 0x17181c, 240);
        p.text("16'-6\"", F_COND, 60, 135, 40, 0x17181c, 240);
      });
      tMuseum = gAtlas.add(860, 100, [](Paint &p) {
        p.all(0x17181c);
        p.text("MUSEUM OF NEW ART", F_HELV, 74, 430, 50, 0xf4f4f0, 820);
      });
      tFrieze = gAtlas.add(1100, 100, [](Paint &p) {
        p.all(0xb8b6b0);
        for (int i = 0; i < 11; i++) {
          float x = 50 + i * 100.f;
          p.disc(0x4a4c50, x, 50, 42);
          p.disc(0xb8b6b0, x, 50, 30);
          p.disc(0x4a4c50, x, 50, 24);
          p.disc(0xe8e8ea, x, 50, 12);
          p.fill(0x4a4c50, x + 44, 10, 12, 80);
        }
        p.fill(0x4a4c50, 0, 0, 1100, 7);
        p.fill(0x4a4c50, 0, 93, 1100, 7);
      });
      tCiti = gAtlas.add(700, 110, [letters](Paint &p) {
        p.all(0x2a3034);
        letters(p, "MERCANTILE CENTER", F_HELV, 62, 0xe8ecf0, 0x0a0c0e);
      });
      tMarket = gAtlas.add(620, 110, [](Paint &p) {
        p.all(0x7a1420);
        p.text("THE MARKET", F_ROCK, 70, 310, 55, 0xf4ead0, 590);
      });
      tAwn = gAtlas.add(620, 110, [](Paint &p) {
        p.all(0x7a1a22);
        p.frame(0xe0c070, 6, 4);
        p.text("THE CHATEAU", F_COPPER, 66, 310, 55, 0xf0dca0, 580);
      });
      tZoo = gAtlas.add(620, 130, [](Paint &p) {
        p.all(0x24382c);
        p.frame(0xc8a050, 7, 5);
        p.text("PARK ZOO", F_COPPER, 84, 310, 65, 0xf0dca0, 580);
      });
      tBoat = gAtlas.add(620, 130, [](Paint &p) {
        p.all(0x24382c);
        p.frame(0xf0e8d0, 7, 4);
        p.text("ROW BOATS  $10 / HR", F_ROCK, 56, 310, 65, 0xf0e8d0, 580);
      });
      tSussex = gAtlas.add(760, 130, [](Paint &p) { p.text("SUSSEX HOUSE", F_COND, 128, 380, 65, 0xff3a2a, 750); });
      tStudio = gAtlas.add(620, 100, [](Paint &p) {
        p.all(0x1a2a5a);
        p.text("DAYBREAK", F_FUTURA, 72, 250, 50, 0xffd040, 420);
        p.fill(0xd8301f, 490, 22, 116, 56);
        p.text("LIVE", F_HELV, 40, 548, 50, 0xffffff, 100);
      });
      tVaria = gAtlas.add(620, 100, [](Paint &p) {
        p.all(0x8a1a1a);
        p.frame(0xf0c040, 6, 4);
        p.text("THE SAMOVAR ROOM", F_COPPER, 52, 310, 50, 0xf8e0a0, 580);
      });
      tClosed = gAtlas.add(330, 100, [](Paint &p) {
        p.all(0xf0f0ec);
        p.frame(0x17181c, 5, 4);
        p.text("ROAD CLOSED", F_COND, 58, 165, 50, 0x17181c, 300);
      });
      tTile = gAtlas.add(330, 100, [](Paint &p) {
        p.all(0x2a5a6a);
        for (int i = 0; i < 11; i++)
          for (int j = 0; j < 3; j++) p.disc((i + j) & 1 ? 0xd8a03a : 0xd8d0b8, 15 + i * 30.f, 18 + j * 32.f, 11);
      });
      tBill = gAtlas.add(880, 240, [](Paint &p) {
        p.all(0xf8f2e0);
        p.fill(0xd8301f, 0, 236, 880, 4);
        p.text("THE WINTER SPECTACULAR", F_COND, 84, 440, 178, 0x17181c, 860);
        p.text("60 DANCERS * 1 TRICK SLED * NIGHTLY 8PM", F_COND, 52, 440, 104, 0xb3141b, 860);
        p.text("ADULT 32.50  CHILD 16  STANDING ROOM 9", F_COND, 44, 440, 44, 0x17181c, 860);
      });
      tLobby = gAtlas.add(420, 240, [](Paint &p) {
        p.all(0x24382c);
        p.fill(0xe8e0c8, 14, 14, 392, 212);
        p.poly(0x8aa860, {{30, 30}, {390, 30}, {390, 210}, {30, 210}});
        p.disc(0x6a9ab8, 300, 80, 46, 34);
        for (int i = 0; i < 6; i++) p.line(0xe8dcb0, 40 + i * 60.f, 40, 80 + i * 52.f, 200, 5);
        p.ring(0x5a5a58, 200, 120, 84, 6);
        p.disc(0xd8301f, 120, 60, 8);
        p.text("YOU ARE HERE", F_HELV, 17, 120, 40, 0x17181c);
        p.text("THE PARK", F_COPPER, 34, 210, 208, 0x24382c, 200);
      });
      for (int i = 0; i < 3; i++)
        tPost[i] = gAtlas.add(230, 240, [i, disc](Paint &p) {
          static const unsigned bg[] = {0x1a2a4a, 0x7a1420, 0xe8dcc0};
          p.all(bg[i]);
          unsigned fg = i == 2 ? 0x24201c : 0xf4ead0;
          const char *a[] = {"PIANO", "THE CITY", "CELLO"}, *b[] = {"A. VOSS", "PHILHARMONIA", "SUITES 1-6"};
          if (i != 1)
            for (int j = 0; j < 9; j++) p.fill(j % 2 ? fg : 0xc8a050, 25 + j * 20.f, 120, 17, 40 + 25 * sinf(j * 1.3f));
          else
            for (int j = 0; j < 4; j++) disc(p, 0xe0b850, 40 + j * 50.f, 140, 20 + j * 4);
          p.text(a[i], F_COPPER, 40, 115, 78, fg, 200);
          p.text(b[i], F_HELV, 22, 115, 40, fg, 200);
        });
      for (int i = 0; i < 12; i++)
        tFlags[i] = gAtlas.add(156, 96, [i, disc](Paint &p) {
          static const unsigned c[12][3] = {{0x2a4aa8, 0xf4f4f0, 0xd8301f}, {0x1a7a3c, 0xf4f4f0, 0xf08a2a}, {0x17181c, 0xd8301f, 0xf2c21a},
                                            {0xf2c21a, 0x2a6ac8, 0xd8301f}, {0xd8301f, 0xf4f4f0, 0xd8301f}, {0x2a8ac8, 0xf4f4f0, 0x2a8ac8},
                                            {0x1a7a3c, 0xf2c21a, 0xd8301f}, {0xf4f4f0, 0x2a4aa8, 0xf4f4f0}, {0xd8301f, 0xf2c21a, 0xd8301f},
                                            {0x1a3a7a, 0xf2c21a, 0x1a3a7a}, {0x2a9a8a, 0xf4f4f0, 0xb3141b}, {0x6a1a3a, 0xf4f4f0, 0x6a1a3a}};
          for (int j = 0; j < 3; j++) {
            if (i % 3 == 0)
              p.fill(c[i][j], j * 52.f, 0, 52, 96);
            else
              p.fill(c[i][2 - j], 0, j * 32.f, 156, 32);
          }
          if (i % 4 == 1) disc(p, c[i][0], 78, 48, 20);
          if (i % 4 == 3) star(p, c[i][1] == 0xf4f4f0 ? 0xd8301f : 0xf4f4f0, 78, 48, 22);
        });
    }
    // ---- shared bits of plaza furniture ----
    void hoop(vec3 c, vec3 u, vec3 v, float R, float r, int seg = 28) {
      vec3 w = norm(cross(u, v));
      patch(m, nr ? seg : seg / 3, nr ? 6 : 3, [&](float a, float b) {
        float t = TAU * a, s = TAU * b;
        vec3 d = u * cosf(t) + v * sinf(t);
        return c + d * (R + r * cosf(s)) + w * (r * sinf(s));
      });
    }
    void umbrella(vec3 p, unsigned c, float r = 1.3f) {
      if (!nr) return;
      m.st = S(0xd8d4c8, M_METAL, .4f, 0, .5f);
      m.cyl(p, p + vec3{0, 2.5f, 0}, .03f, .03f, 6, false);
      for (int i = 0; i < 8; i++) {
        float a = TAU * i / 8, b = TAU * (i + 1) / 8;
        vec3 A = p + vec3{cosf(a) * r, 2.05f, sinf(a) * r}, B = p + vec3{cosf(b) * r, 2.05f, sinf(b) * r}, t = p + vec3{0, 2.55f, 0};
        m.st = S(i & 1 ? 0xeee8d8 : c, M_CLOTH, .9f);
        vec3 n = norm(cross(B - A, t - A));
        uint32_t k0 = m.vert(A, n, {0, 0});
        m.vert(B, n, {1, 0});
        m.vert(t, n, {.5f, 1});
        m.tri(k0, k0 + 1, k0 + 2);
        m.quad(A - vec3{0, .18f, 0}, B - vec3{0, .18f, 0}, B, A);
      }
      m.st = S(0xe8e4d8, M_PLAIN, .4f);
      m.cyl(p + vec3{0, .72f, 0}, p + vec3{0, .76f, 0}, .5f, .5f, 14);
      k.solid(SOL_CYL, p, {.45f, 0, .45f}, 0, p.y, p.y + .76f, p.y + .76f, SF_METAL, true);
      for (int i = 0; i < 3; i++) {
        float a = i * 2.1f + p.x;
        vec3 q = p + vec3{cosf(a) * .85f, 0, sinf(a) * .85f};
        m.st = iron();
        m.box(q + vec3{0, .45f, 0}, {.2f, .02f, .2f});
        m.box(q + vec3{cosf(a) * .19f, .68f, sinf(a) * .19f}, {.03f, .22f, .16f});
        for (float e : {-.17f, .17f})
          for (float g : {-.17f, .17f}) m.box(q + vec3{e, .22f, g}, {.012f, .22f, .012f}, 12);
      }
    }
    void railings(vec3 a, vec3 b, float h, Finish f, bool solid = true) {  // iron fence of spear-headed bars
      vec3 d = b - a;
      float L = len(d);
      d = d / L;
      vec3 s{-d.z, 0, d.x};
      m.st = f;
      vec3 u{0, 1, 0};
      for (float y : {.12f, h - .18f}) {
        vec3 p = a + u * y, q = b + u * y;
        m.quad(p, q, q + u * .05f, p + u * .05f);
      }
      if (!nr) {
        m.st = S(f.col, M_FENCE);
        m.quadUV(a, b, b + u * h, a + u * h, {0, 0, L, h});
        return;
      }
      int n = (int)(L / .17f);
      for (int i = 0; i <= n; i++) {
        vec3 p = a + d * (L * i / n), e = d * .011f, g = s * .011f;
        m.quad(p - e, p + e, p + e + u * h, p - e + u * h);
        m.quad(p - g, p + g, p + g + u * h, p - g + u * h);
      }
      for (int i = 0; i <= (int)(L / 3); i++) {
        vec3 p = a + d * std::min(L, i * 3.f);
        m.box(p + u * (h * .53f), {.035f, h * .53f, .035f}, 4);
        m.ball(p + u * (h * 1.08f), {.06f, .07f, .06f}, 6, 4);
      }
      if (solid) k.solid(SOL_BOX, (a + b) * .5f, {L * .5f, 0, .06f}, atan2f(d.z, d.x), a.y - .1f, a.y + h, a.y + h, SF_METAL, true);
    }

    // ---- Meridian Center: three blocks of limestone slabs round a sunken rink ----
    void rock(const Block &b) {
      street(b);
      if (b.n == 49)
        rink();
      else if (b.n == 50)
        musicHall();
      else
        studios();
    }
    void rink() {
      const float T = C + 12 * .17f, Z0 = -216.5f, Z1 = -163.5f, zc = -190;
      Finish f = face(0xc2b69e, 3), st = lime(), pav = S(0xa8a296, M_STONE, .6f, 0, .9f), red = S(0x6a3a34, M_STONE, .35f, 0, 1);
      // the slab: 259 m of ribbed limestone stepping back at its east end
      Poly base = rc(632, 716, -213, -167);
      const float g = C + 6.8f;
      lobby(base[3], base[0], C, 6.8f, bronze(), 1);
      for (float z : {-166.97f, -213.03f}) {
        vec2 a{632, z}, b{637.7f, z};
        if (z > -190)
          wall(a, b, C, g, st);
        else
          wall(b, a, C, g, st);
      }
      shopRow({637.7f, -167}, {700, -167}, C, 6.8f, 0xb8ac94, 41);
      shopRow({700, -213}, {637.7f, -213}, C, 6.8f, 0xb8ac94, 57);
      wall({700, -167}, base[1], C, g, st);
      wall(base[2], {700, -213}, C, g, st);
      solidP(base, 0, g);
      wall(base[1], base[2], C, g, st);
      tower({{base, 42},
             {rc(636, 713, -208, -172), 118},
             {rc(640, 709, -205, -175), 190},
             {rc(640, 703, -204.6f, -175.4f), 225},
             {rc(640, 696, -204, -176), 259}},
            g, f, st, 11, 6.4f, .9f, .45f, 6.8f);
      plant(645, 690, -200, -180, 259, 5);
      for (float s : {-1.f, 1.f}) {
        MB w = s > 0 ? fr({652, -176}, {684, -176}, 249) : fr({684, -204}, {652, -204}, 249);
        decal(w, {0, 0, .9f}, {32, 0, 0}, {0, 8.5f, 0}, tMerid, .35f);
      }
      {  // east front over the plaza: three tall bays, a gilded relief, bronze doors
        MB w = fr({716, -167}, {716, -213}, T);
        w.st = st;
        for (int i = 0; i < 4; i++) w.bbox({14.6f + i * 5.6f - .8f, 0, 0}, {14.6f + i * 5.6f + .8f, 13, 1.1f}, 16);
        w.bbox({12, 11.4f, 0}, {34, 13.4f, 1.4f}, 16);
        for (int i = 0; i < 3; i++) {
          float x = 15.4f + i * 5.6f;
          decal(w, {x, 0, .05f}, {4, 0, 0}, {0, 5, 0}, tEntry);
          decal(w, {x, 5.4f, .12f}, {4, 0, 0}, {0, 5.4f, 0}, tRelief, .02f);
        }
        if (nr) {
          w.st = bronze();
          for (int i = 0; i < 3; i++) w.bbox({15.4f + i * 5.6f, 5, 0}, {19.4f + i * 5.6f, 5.4f, .3f}, 16);
        }
        decal(w, {15, 11.75f, 1.42f}, {16, 0, 0}, {0, 1.2f, 0}, tPlaque, .02f);
      }
      // the upper terrace, a ring of stone round the court
      for (auto &q : {vec4{716, 726, -212.6f, -167.4f}, vec4{746, 753, -212.6f, -167.4f}, vec4{726, 746, -212.6f, -208}, vec4{726, 746, -172, -167.4f}}) {
        paving(q.x, q.y, q.z, q.w, T, pav);
        if (nr) k.solidBox({q.x, 0, q.z}, {q.y, T, q.w}, SF_CONCRETE);
      }
      walls({{726, -208}, {746, -208}, {746, -172}, {726, -172}}, C, T, red);
      for (float z : {-212.6f, -167.4f})
        for (auto &q : {vec2{716, 718}, vec2{752, 753}}) box({q.x, C, z - .1f}, {q.y, T, z + .1f}, st, -1, false, 4);
      stairs({735, C, Z1}, -PI / 2, 34, 12, .17f, .325f, S(0xb4ac9c, M_STONE, .7f, 0, 1), 1, 3);
      stairs({735, C, Z0}, PI / 2, 34, 12, .17f, .325f, S(0xb4ac9c, M_STONE, .7f, 0, 1), 1, 3);
      stairs({742.4f, C, -181}, 0, 5, 12, .17f, .30f, granite(0x8a5a50), 1, 1);
      slope({739.5f, C, -199}, 0, 6.5f, 5, T - C, S(0x9a948a, M_STONE, .7f, 0, 1));
      if (nr) {
        for (float z : {-201.6f, -196.4f}) k.pipeRail({746.2f, T + .62f, z}, {739.6f, C + .62f, z}, .032f, steel(), "Rink Rail", 1.6f);
      }
      // low walls along the edge: seats for tourists, ledges for everyone else
      for (float z : {-207.9f, -172.1f}) ledge({727, T, z - .28f}, {745, T + .42f, z + .28f}, "Rink Ledge", 0x7a4a42);
      ledge({725.4f, T, -206}, {726, T + .42f, -199}, "Rink Ledge", 0x7a4a42);
      ledge({725.4f, T, -181}, {726, T + .42f, -174}, "Rink Ledge", 0x7a4a42);
      ledge({746, T, -195.8f}, {746.6f, T + .42f, -192}, "Rink Ledge", 0x7a4a42);
      {
        MB q = k.mb();
        decal(q, {741.6f, C + .02f, -174}, {0, 0, -32}, {-13.2f, 0, 0}, tRink);
        m.st = S(0xe8e8e4, M_PLAIN, .4f);
        m.quad({726.1f, C + .008f, -172.1f}, {742.2f, C + .008f, -172.1f}, {742.2f, C + .008f, -207.9f}, {726.1f, C + .008f, -207.9f});
      }
      // the golden fire-bringer on his rock over the water
      pool({726.4f, C, -197.5f}, {730, C + .42f, -182.5f}, "Fountain Ledge", 0x6a3a34);
      box({724.6f, C, -198}, {726.2f, T + 1.5f, -182}, red, SF_CONCRETE);
      {
        MB w = fr({726.2f, -182.4f}, {726.2f, -197.6f}, T - .3f);
        decal(w, {.8f, 0, .02f}, {13.6f, 0, 0}, {0, 1.3f, 0}, tPlaque);
      }
      for (int i = 0; i < 4; i++)
        box({726.6f + i * .15f, C, -192.6f + i * .55f}, {729.4f - i * .2f, C + .7f + i * .38f, -187.4f - i * .55f}, granite(0x7a746c),
            i == 3 ? SF_CONCRETE : -1);
      {
        vec3 p{728, C + .55f, -190};
        const float s = 2.5f;
        figure(p, PI / 2, s, gold(),
               {{-.05f, .98f, 0},
                {.36f, 1.20f, .02f},
                {.62f, 1.44f, .02f},
                {.92f, 1.02f, -.42f},
                {.62f, 1.05f, -.38f},
                {.70f, 1.98f, .30f},
                {.45f, 1.62f, .40f},
                {-.20f, .66f, -.18f},
                {-.62f, .70f, -.20f},
                {.18f, .62f, .16f},
                {-.16f, .42f, .16f}});
        m.st = gold();
        hoop(p + vec3{0, 1.25f * s, 0}, {0, 0, 1}, {0, 1, 0}, 1.28f * s, .06f * s, 40);
        m.ball(p + vec3{-.30f * s, 2.06f * s, .70f * s}, {.12f * s, .2f * s, .12f * s}, 8, 6);
        if (nr) k.emit.push_back({4, {728, C + .5f, -195.4f}}), k.emit.push_back({4, {728, C + .5f, -184.6f}});
      }
      for (int i = 0; i < 7; i++)
        for (float z : {-208.9f, -171.1f}) flag({727.6f + i * 2.8f, T, z}, 7.4f, tFlags[(i * 2 + (z > -190)) % 12], .5f);
      for (int i = 0; i < 6; i++) flag({747.4f, T, -205.5f + i * 6.2f + (i > 2 ? 3.4f : 0)}, 7.4f, tFlags[(i + 5) % 12], .5f);
      for (int i = 0; i < 3; i++) umbrella({744.6f, C, -193 + i * 3.2f}, i & 1 ? 0xf2c21a : 0xd8301f, 1.25f);
      for (int i = 0; i < 5; i++) umbrella({720.5f, T, -207 + i * 2.7f + (i > 1 ? 24 : 0)}, 0x2f6a4a, 1.25f);
      // the garden walk climbs from Fifth Avenue between two low houses, with stepped beds and pools down the middle
      slope({779, C, zc}, PI, 26, 14, T - C, pav, SF_CONCRETE, false);
      for (int i = 0; i < 6; i++) {
        float x1 = 777.2f - i * 4.1f, x0 = x1 - 3.5f, y = C + (779 - x0) / 26 * (T - C) + .38f;
        vec3 lo{x0, C, zc - 1.7f}, hi{x1, y, zc + 1.7f};
        if (i % 2)
          pool(lo, hi, "Garden Ledge", 0x8a857c);
        else
          bed(lo, hi, "Garden Ledge", 70 + i, .8f, .4f);
      }
      if (nr) {
        k.wire({{753.2f, T + 7, zc - 7}, {753.2f, T + 6.4f, zc}, {753.2f, T + 7, zc + 7}}, .01f);
        k.kicker(749.6f, -186, PI, 2.6f, 1.8f, 1.0f, T);
      }
      for (float s : {-1.f, 1.f}) {
        float z0 = s < 0 ? Z0 : zc + 7, z1 = s < 0 ? zc - 7 : Z1;
        Poly p = rc(753, 779, z0, z1);
        Finish w1 = face(0xc6baa2, 1);
        shopRow(p[1], p[2], C, 5.1f, 0xb8ac94, 23 + (int)s, s < 0 ? 2 : 1);
        if (s < 0)
          shopRow(p[2], p[3], C, 5.1f, 0xb8ac94, 61, 1);
        else
          shopRow(p[0], p[1], C, 5.1f, 0xb8ac94, 67, 2);
        wall(s < 0 ? p[0] : p[2], s < 0 ? p[1] : p[3], C, C + 5.1f, st);
        wall(p[3], p[0], C, C + 5.1f, st);
        solidP(p, 0, C + 5.1f);
        tower({{p, C + 5.1f + 17}, {rc(757, 775, z0 + 3, z1 - 3), C + 5.1f + 23.8f}}, C + 5.1f, w1, st, 31 + (int)s * 3, 0, 0, 0, 6.8f);
        cornice(p, C + 21, 1.3f, .5f, st);
        for (float z : {z0 + 1.2f, z1 - 1.8f}) box({754, C + 22.1f, z}, {778, C + 23.4f, z + .7f}, S(0x4a6a2c, M_LEAF, .9f, 0, 1), -1, false, 4);
        if (nr)
          for (int i = 0; i < 4; i++) shrub({755.4f + i * 7, C + 22.1f, (z0 + z1) * .5f + s * 7.6f}, 3.2f, 0x5a7a30, i);
        MB w = fr(p[1], p[2], C);
        float rc_ = len(p[2] - p[1]) * .5f;
        w.st = st;
        w.bbox({rc_ - 2.8f, 5.2f, 0}, {rc_ + 2.8f, 12, .28f}, 16);
        decal(w, {rc_ - 2.2f, 6, .3f}, {4.4f, 0, 0}, {0, 5.4f, 0}, tRelief);
        if (nr) {
          MB q = s < 0 ? fr(p[0], p[1], C) : fr(p[2], p[3], C);
          for (int i = 0; i < 4; i++) {
            float x = 1.6f + i * 6.2f, wx = s < 0 ? 753 + x + 2 : 779 - x - 2, y = (779 - wx) / 26 * (T - C) + 1.0f;
            q.st = S(0xffffff, M_SHOPWIN, .1f);
            q.quadUV({x, y, .06f}, {x + 4, y, .06f}, {x + 4, y + 2.1f, .06f}, {x, y + 2.1f, .06f},
                     {25.2f * (9 + i % 2 * 4) + 2, .5f, 25.2f * (9 + i % 2 * 4) + 6, 2.6f});
            q.st = bronze();
            q.bbox({x - .1f, y - .12f, 0}, {x + 4.1f, y, .22f}, 16);
            q.bbox({x - .1f, y + 2.1f, 0}, {x + 4.1f, y + 2.25f, .22f}, 16);
            for (float e : {x - .1f, x + 4}) q.bbox({e, y, 0}, {e + .1f, y + 2.1f, .18f}, 16);
          }
        }
      }
    }
    // Small rounded tree or bush of leaf cards for tubs, terraces and roof gardens.
    void shrub(vec3 p, float h, unsigned c, int seed, int n = 90) {
      if (!nr) {
        m.crown(p + vec3{0, h * .62f, 0}, {h * .38f, h * .40f, h * .38f}, rgb(c), seed);
        return;
      }
      Rng r(seed + 700);
      m.st = S(0x4a3a2c, M_WOOD, .9f, 0, 1);
      m.cyl(p, p + vec3{0, h * .5f, 0}, .07f, .05f, 6, false);
      leaves(p + vec3{0, h * .62f, 0}, {h * .36f, h * .38f, h * .36f}, n, h * .11f, c, r);
    }
    // Five-sided cards of leaves scattered through a shell, each with one picture of a branch.
    void leaves(vec3 c, vec3 h, int n, float s0, unsigned col, Rng &r) {
      vec3 lc = rgb(col);
      for (int i = 0; i < n; i++) {
        vec3 d = r.dir(), t = c + d * h * r.r(.72f, 1), nn = norm(d + r.dir() * .7f), u = norm(cross(nn, r.dir())), w = cross(nn, u),
             ln = norm(d * 1.3f + nn * .4f);
        float s = s0 * r.r(.75f, 1.25f), q = r.r(.70f, 1.14f) * (.86f + .16f * d.y);
        m.st = S(vec3{lc.x * q, lc.y * q * r.r(.9f, 1.1f), lc.z * q}, M_LEAF, .8f);
        vec2 o{(float)r.i(9), (float)r.i(9)};
        uint32_t a = 0;
        for (int k = 0; k < 5; k++) {
          float x = cosf(TAU * k / 5) * 1.2f, y = sinf(TAU * k / 5) * 1.2f;
          uint32_t v = m.vert(t + u * (s * x) + w * (s * y), ln, {o.x + .5f + x * .41f, o.y + .5f + y * .41f});
          if (!k) a = v;
        }
        for (uint32_t k = 1; k < 4; k++) m.tri(a, a + k, a + k + 1);
      }
    }
    void musicHall() {
      const float Z0 = -292.5f, Z1 = -239.5f;
      Finish st = S(0xb6ac98, M_STONE, .8f, 0, .9f), f = face(0xc2b69e, 3), t = lime();
      Poly h = rc(629, 690, Z0, Z1);
      solidP(h, 0, 36);
      walls(h, C + 5.1f, 36, st);
      wall({690, Z1}, {690, Z0}, C, C + 5.1f, st);
      lid(h, 36, roofing());
      cornice(h, 34.4f, 1.8f, .6f, t);
      shopRow({690, Z0}, {629, Z0}, C, 5.1f, 0xb0a690, 87, 2);
      lobby({629, -264}, {629, Z1}, C, 5.1f, S(0xc8a050, M_METAL, .3f, 0, .8f), 2, false);
      shopRow({629, Z0}, {629, -264}, C, 5.1f, 0xb0a690, 81, 1);
      {
        MB w = fr({629, Z1}, {690, Z1}, C);
        w.st = S(0x2a2624, M_STONE, .4f, 0, 1);
        w.quad({0, 0, 0}, {61, 0, 0}, {61, 5.1f, 0}, {0, 5.1f, 0});
        for (int i = 0; i < 8; i++) {
          float x = 2 + i * 7.4f;
          if (i % 2) {
            decal(w, {x, 0, .06f}, {3.2f, 0, 0}, {0, 4.4f, 0}, tEntry);
          } else {
            decal(w, {x, 1.2f, .06f}, {5.6f, 0, 0}, {0, 1.6f, 0}, tBill, .05f);
            decal(w, {x, 3, .06f}, {5.6f, 0, 0}, {0, .6f, 0}, tMarq, .1f);
          }
        }
        w = fr({629, Z1}, {690, Z1}, 0);
        for (int i = 0; i < 3; i++) {
          float x = 21 + i * 13.f;
          for (int j = 0; j < (nr ? 3 : 1); j++) {
            static const unsigned c[] = {0x8a6a3a, 0x4a6a78, 0xc89a48};
            w.st = S(c[(i + j) % 3], M_METAL, .4f, 0, .5f);
            w.cyl({x, 21, .05f}, {x, 21, .4f + j * .2f}, 4.4f - j * 1.3f, 4.4f - j * 1.3f, nr ? 32 : 10);
          }
        }
        for (int i = 1; i < 5 && nr; i++) {
          w.st = t;
          w.bbox({1 + i * 13.f, 8, 0}, {2 + i * 13.f, 34, .5f}, 16);
        }
      }
      {
        MB w = fr({629, Z0}, {629, Z1}, 0);
        w.st = S(0xffffff, M_WINDOW, .1f);
        for (int i = 0; i < 5; i++) {
          float x = 14 + i * 5.2f;
          w.quadUV({x, 12, .05f}, {x + 3, 12, .05f}, {x + 3, 30, .05f}, {x, 30, .05f}, {x, 0, x + 3, 18});
        }
        if (nr)
          for (int i = 0; i < 6; i++) {
            w.st = t;
            w.bbox({12.0f + i * 5.2f, 9, 0}, {13.0f + i * 5.2f, 34, .6f}, 16);
          }
      }
      // the wrap-round marquee: bill boards, neon bands and a ceiling of bulbs
      struct Bx {
        vec3 a, b;
      };
      for (auto &q : {Bx{{625, 4.4f, -264}, {629.2f, 7.3f, Z1 + 3.6f}}, Bx{{629.2f, 4.4f, Z1 - .2f}, {657, 7.3f, Z1 + 3.6f}}}) {
        box(q.a, q.b, S(0x1a1a20, M_METAL, .4f, 0, .3f), SF_METAL, true);
        for (int j = 0; j < 3; j++) {
          m.st = lit(j == 1 ? 0x40b0ff : 0xff3a2a, .35f);
          float y = 7.35f + j * .3f, e = .1f + j * .45f;
          m.bbox({q.a.x + e, y, q.a.z + e}, {q.b.x - e, y + .14f, q.b.z - e}, 4);
        }
        m.st = lit(0xffd890, .25f);
        if (nr)
          for (float x = q.a.x + .5f; x < q.b.x; x += .75f)
            for (float z = q.a.z + .5f; z < q.b.z; z += .75f) m.box({x, 4.38f, z}, {.05f, .03f, .05f}, 8);
        else
          m.quad({q.a.x, 4.36f, q.a.z}, {q.b.x, 4.36f, q.a.z}, {q.b.x, 4.36f, q.b.z}, {q.a.x, 4.36f, q.b.z});
      }
      {
        MB w = fr({625, -264}, {625, Z1 + 3.6f}, 0);
        decal(w, {1, 4.7f, .05f}, {8.6f, 0, 0}, {0, 2.3f, 0}, tBill, .14f);
        decal(w, {10.4f, 4.7f, .05f}, {17, 0, 0}, {0, 2.2f, 0}, tMarq, .22f);
        w = fr({625, Z1 + 3.6f}, {657, Z1 + 3.6f}, 0);
        decal(w, {.8f, 4.7f, .05f}, {17, 0, 0}, {0, 2.2f, 0}, tMarq, .22f);
        decal(w, {19, 4.7f, .05f}, {8.6f, 0, 0}, {0, 2.3f, 0}, tBill, .14f);
        w = fr({629, -264}, {625, -264}, 0);
        decal(w, {.2f, 4.7f, .05f}, {3.6f, 0, 0}, {0, 2.3f, 0}, tBill, .14f);
      }
      for (int q = 0; q < 2; q++) {
        vec3 a = q ? vec3{633, 0, Z1} : vec3{629, 0, -243.4f}, d = q ? vec3{0, 0, 1} : vec3{-1, 0, 0}, s = q ? vec3{1, 0, 0} : vec3{0, 0, 1};
        const float y0 = 9.4f, H = 19.6f, W = 4;
        vec3 u{0, H, 0};
        m.st = S(0x7a1420, M_METAL, .5f);
        vec3 lo = a + d * .4f - s * .35f, hi = a + d * (.4f + W) + s * .35f;
        m.bbox({std::min(lo.x, hi.x), y0, std::min(lo.z, hi.z)}, {std::max(lo.x, hi.x), y0 + H, std::max(lo.z, hi.z)});
        for (float e : {-1.f, 1.f}) {
          vec3 r = d * (e > 0 ? -W : W), o = a + d * (e > 0 ? .4f + W : .4f) + s * (e * .37f) + vec3{0, y0, 0};
          decal(m, o, r, u, tHall, .3f);
          m.st = lit(0x40b0ff, .4f);
          for (float g : {.45f, .35f + W}) m.box(a + d * g + s * (e * .42f) + vec3{0, y0 + H * .5f, 0}, {.05f, H * .5f, .05f}, 12);
        }
      }
      tower({{rc(650, 690, -291, -262), 120}}, 36, f, t, 21, 6.4f, .8f, .4f, 35.8f);
      plant(654, 686, -288, -265, 120, 8);
      if (nr) {
        bench_(694, -262, 0);
        bench_(694, -252, 0);
        lantern({694, C, -257});
        lantern({694, C, -280});
      }
      // the office slab on Fifth with its forecourt and the giant holding up the heavens
      Poly s = rc(702, 754, -287, -245);
      solidP(s, 0, C + 6.8f);
      shopRow(s[0], s[1], C, 6.8f, 0xb8ac94, 33);
      shopRow(s[2], s[3], C, 6.8f, 0xb8ac94, 37);
      wall(s[3], s[0], C, C + 6.8f, t);
      lobby({754, -256}, {754, -276}, C, 11.9f, bronze(), 3, false);
      tower({{s, 62}, {rc(706, 750, -284, -248), 130}, {rc(712, 744, -281, -251), 156}}, C + 6.8f, f, t, 27, 6.4f, .8f, .4f, 6.8f);
      plant(716, 740, -278, -254, 156, 9);
      for (float e : {-1.f, 1.f}) {
        float z0 = e < 0 ? Z0 : -256, z1 = e < 0 ? -276 : Z1;
        plain(754, 779, z0, z1, 26, 0xc6baa2, 1, 0xb8ac94, 45 + (int)e, e < 0 ? 6 : 3);
      }
      for (int i = 0; i < 4; i++) box({757, C, -274.5f + i * 5.4f}, {758.4f, 13, -273.1f + i * 5.4f}, granite(0x6a6a64), SF_CONCRETE);
      box({754, 13, -276}, {759, 14.4f, -256}, t);
      {
        vec3 p{769, C, -266};
        box(p + vec3{-3, 0, -3}, p + vec3{3, .42f, 3}, granite(0x55524e), -1, false, 4);
        if (nr) {
          ledge(p + vec3{-3, 0, -3}, p + vec3{3, .42f, 3}, "Giant's Plinth", 0x55524e);
        }
        box(p + vec3{-1.3f, .42f, -1.3f}, p + vec3{1.3f, 3, 1.3f}, granite(0x55524e), SF_CONCRETE);
        const float s2 = 2.9f;
        p.y += 3;
        figure(p, 0, s2, bronze(),
               {{0, .82f, 0},
                {.06f, 1.24f, 0},
                {.20f, 1.48f, 0},
                {.02f, 1.62f, -.62f},
                {-.06f, 1.40f, -.44f},
                {.02f, 1.62f, .62f},
                {-.06f, 1.40f, .44f},
                {.36f, .62f, -.18f},
                {.10f, .05f, -.22f},
                {.42f, .74f, .2f},
                {.40f, .05f, .24f}});
        vec3 c = p + vec3{-.1f, 1.62f * s2 + 1.5f, 0};
        m.st = bronze();
        hoop(c, {1, 0, 0}, {0, 1, 0}, 2.9f, .10f);
        hoop(c, {0, 0, 1}, {0, 1, 0}, 2.9f, .10f);
        hoop(c, norm(vec3{1, .4f, 0}), {0, 0, 1}, 2.95f, .16f);
        hoop(c, norm(vec3{1, -.4f, 0}), {0, 0, 1}, 2.6f, .08f);
        m.cyl(c - vec3{1.4f, 2.7f, 0}, c + vec3{1.4f, 2.7f, 0}, .06f, .06f, 6);
      }
    }
    void bench_(float x, float z, float yaw) {
      if (nr) {
        float y = k.ground(x, z, 30).y;
        k.prop(PR_BENCH, {x, y, z}, yaw);
      }
    }
    void studios() {
      const float Z0 = -140.5f, Z1 = -87.5f;
      plain(629, 667, Z0, Z1, 78, 0xb8aa8c, 1, 0xc8bca2, 51, 13, 58, 4);
      plain(741, 779, Z0, Z1, 102, 0xc2b69e, 3, 0xc6bba2, 57, 7, 62, 5);
      Finish f = face(0xc2b69e, 3), t = lime();
      Poly p = rc(692, 735, -117, Z1);
      solidP(p, 0, C + 6.8f);
      shopRow(p[0], p[1], C, 6.8f, 0xb8ac94, 95);
      for (int i = 1; i < 4; i++) wall(p[i], p[(i + 1) & 3], C, C + 6.8f, t);
      tower({{p, 74}, {rc(696, 731, -114, -90.5f), 139}}, C + 6.8f, f, t, 63, 6.4f, .8f, .4f, 6.8f);
      plant(700, 728, -111, -93, 139, 4);
      // breakfast television behind plate glass, facing the plaza
      Poly q = rc(694, 734, Z0, -117);
      walls(q, C, 9.4f, curtain(0x30363a, 2));
      solidP(q, 0, 10);
      box({693.6f, 9.2f, Z0 - .4f}, {734.4f, 10.4f, -117}, S(0x2a3038, M_METAL, .4f, 0, .4f));
      {
        MB w = fr({734, Z0}, {694, Z0}, 0);
        decal(w, {11, 9.3f, .45f}, {18, 0, 0}, {0, 2.9f, 0}, tStudio, .2f);
        w.st = S({1, 1, 1}, M_SCREEN, .3f, .25f, 3 / 16.f);
        w.quadUV({26, 2.4f, .2f}, {38, 2.4f, .2f}, {38, 8.6f, .2f}, {26, 8.6f, .2f}, {0, 0, 1, 1});
        w.st = iron();
        if (nr) w.bbox({25.8f, 2.2f, 0}, {38.2f, 8.8f, .16f}, 16);
      }
      // the pocket plaza beside it: granite blocks to grind, a dry fountain wall, planters
      paving(667, 692, Z0, Z1, C + .012f, S(0x9a968e, M_PAVER, .8f));
      ledge({671, C, -132}, {672, C + .45f, -118}, "Studio Ledge");
      ledge({676, C, -108}, {688, C + .38f, -107}, "Studio Ledge");
      ledge({676, C, -101}, {688, C + .55f, -100.2f}, "Studio Ledge", 0x7a4a42);
      if (nr) {
        k.slab({677, C, -128}, {686, C + .2f, -124}, S(0xa39c92, M_STONE, .7f, 0, 1), SF_CONCRETE);
        for (float z : {-128.f, -124.f}) k.rail({{677, C + .2f, z}, {686, C + .2f, z}}, SF_CONCRETE, "Manual Pad");
        k.pipeRail({681, C + .42f, -118}, {681, C + .42f, -112}, .034f, steel(), "Flat Bar", 3);
      }
      bed({669, C, -99}, {673, C + .5f, -91}, "Planter Ledge", 5);
      bed({669, C, -112}, {673, C + .5f, -104}, "Planter Ledge", 6);
      for (float z : {-95.f, -108.f, -136.f}) {
        if (nr) k.prop(PR_TREE_B, {z < -130 ? 688.f : 671.f, z < -130 ? C : C + .5f, z}, z);
      }
      for (int i = 0; i < 5; i++) flag({690.4f, C, -139 + i * 4.4f}, 7.4f, tFlags[i * 2 + 1], .5f);
      bench_(690, -98, -PI / 2);
    }
    // ---- the cathedral: twin spires on Fifth, nave, transept, lady chapel ----
    Finish marble(float q = 1) const { return S(rgb(0xc4bfb2) * q, M_STONE, .8f, 0, .35f); }
    // Square turret or pinnacle with a crocketed point.
    void pinnacle(vec3 p, float w, float h, float tip) {
      m.st = marble();
      m.bbox(p - vec3{w, 0, w}, p + vec3{w, h, w}, 4);
      cone(rc(p.x - w, p.x + w, p.z - w, p.z + w), p.y + h, p + vec3{0, h + tip, 0}, marble(.95f));
      if (nr) {
        m.bbox(p + vec3{-w * 1.25f, h - .15f, -w * 1.25f}, p + vec3{w * 1.25f, h + .08f, w * 1.25f});
        m.box(p + vec3{0, h + tip, 0}, {w * .22f, w * .3f, w * .22f});
      }
    }
    void gothicWindow(MB &w, float cx, float y0, float hw, float spring, float rise) {
      Arch a{cx, hw, y0, spring, rise, true};
      pane(w, a, .06f, S({.40f, .40f, .44f}, M_SIGN, .25f, .02f, 1), &tLancet);
      if (nr) {
        archTrim(w, a, hw * .22f + .1f, .32f, marble(1.05f));
        w.st = marble();
        w.bbox({cx - hw * 1.3f, y0 - .3f, 0}, {cx + hw * 1.3f, y0, .42f}, 16);
        w.bbox({cx - .07f, y0, .06f}, {cx + .07f, spring + rise * .72f, .2f}, 16);
      }
    }
    void gable(MB &w, float x0, float x1, float y0, float h, float z, Finish f, bool cope = true) {
      w.st = f;
      uint32_t a = w.vert({x0, y0, z}, {0, 0, 1}, {x0, y0});
      w.vert({x1, y0, z}, {0, 0, 1}, {x1, y0});
      w.vert({(x0 + x1) * .5f, y0 + h, z}, {0, 0, 1}, {(x0 + x1) * .5f, y0 + h});
      w.tri(a, a + 1, a + 2);
      if (nr && cope)
        for (float s : {-1.f, 1.f}) {
          vec3 p{s < 0 ? x0 : x1, y0, z}, q{(x0 + x1) * .5f, y0 + h, z}, u = norm(vec3{-(q.y - p.y) * s * -1, fabsf(q.x - p.x), 0}) * .35f;
          w.st = marble(1.06f);
          w.quad(p + vec3{0, 0, .3f}, q + vec3{0, 0, .3f}, q + u + vec3{0, 0, .3f}, p + u + vec3{0, 0, .3f});
          w.quad(p + u + vec3{0, 0, .3f}, q + u + vec3{0, 0, .3f}, q + u - vec3{0, 0, .3f}, p + u - vec3{0, 0, .3f});
          w.quad(p + vec3{0, 0, .3f}, q + vec3{0, 0, .3f}, q, p);
        }
    }
    void patrick(const Block &b) {
      street(b);
      const float T = C + 8 * .17f, zc = -266;
      Finish st = marble(), slate = S(0x5c6866, M_ROOF, .8f);
      // platform and the broad flight up from Fifth
      paving(808.4f, 934, -287, -245, T, S(0xa8a49a, M_STONE, .7f, 0, 1));
      if (nr) k.solidBox({808.4f, 0, -287}, {934, T, -245}, SF_CONCRETE);
      walls(rc(808.4f, 934, -287, -245), C, T, marble(.85f));
      stairs({805, C, zc}, 0, 42, 8, .17f, .425f, S(0xaaa69c, M_STONE, .7f, 0, 1), 1, 4);
      if (nr)
        for (float z : {-287.f, -245.f}) k.rail({{809, T, z}, {934, T, z}}, SF_CONCRETE, "Church Ledge");
      // west front
      MB w = fr({816, -286}, {816, -246}, T);
      Arch door{20, 2.7f, 0, 5.2f, 4.6f, true};
      arched(w, 10.5f, 29.5f, 0, 14, door, 1.8f, st, marble(.8f));
      pane(w, door, -1.8f, S({1, 1, 1}, M_SIGN, .5f, 0, 1), &tDoor);
      if (nr)
        for (int i = 0; i < 3; i++) archTrim(w, {20, 2.7f + i * .42f, 0, 5.2f, 4.6f + i * .42f, true}, .40f, .55f - i * .16f, marble(1 - i * .05f));
      gable(w, 15.4f, 24.6f, 11.3f, 6.4f, .6f, marble(1.04f));
      w.st = st;
      w.quad({10.5f, 14, 0}, {29.5f, 14, 0}, {29.5f, 30, 0}, {10.5f, 30, 0});
      gable(w, 10.5f, 29.5f, 30, 11, 0, st);
      decal(w, {15.2f, 17.6f, .12f}, {9.6f, 0, 0}, {0, 9.6f, 0}, tRose, .02f, {.42f, .42f, .46f});
      {
        m.st = marble(1.05f);
        hoop({815.9f, T + 22.4f, zc}, {0, 0, 1}, {0, 1, 0}, 4.9f, .32f, 30);
      }
      if (nr)
        for (int i = 0; i < 9; i++) gothicWindow(w, 12.4f + i * 1.9f, 28.4f, .5f, 30.2f, .9f);
      for (float s : {-1.f, 1.f}) {
        float z0 = s < 0 ? -286 : -256.5f, z1 = z0 + 10.5f, c = (z0 + z1) * .5f, x1 = 826.5f, cx = 821.25f;
        Poly p = rc(816, x1, z0, z1);
        solidP(p, T - .1f, 50);
        MB f = fr({816, z0}, {816, z1}, T);
        Arch d{5.25f, 1.9f, 0, 4.2f, 3.4f, true};
        arched(f, 0, 10.5f, 0, 13, d, 1.4f, st, marble(.8f));
        pane(f, d, -1.4f, S({1, 1, 1}, M_SIGN, .5f, 0, 1), &tDoor);
        if (nr)
          for (int i = 0; i < 2; i++) archTrim(f, {5.25f, 1.9f + i * .38f, 0, 4.2f, 3.4f + i * .38f, true}, .36f, .45f - i * .15f, marble());
        gable(f, 1.8f, 8.7f, 8.2f, 5, .5f, marble(1.04f));
        for (int i = 0; i < 4; i++) wall(p[i], p[(i + 1) & 3], i == 3 ? T + 13 : T, 50, st);
        for (int i = 0; i < 4; i++) {
          if (i == 1) continue;
          MB g = fr(p[i], p[(i + 1) & 3], T);
          if (i == 3 || (i == 0) == (s > 0)) gothicWindow(g, 5.25f, 17, 2.1f, 25, 4);
          gothicWindow(g, 3.2f, 33.5f, 1.15f, 40, 2.4f);
          gothicWindow(g, 7.3f, 33.5f, 1.15f, 40, 2.4f);
          if (nr) {
            gable(g, 2.2f, 8.3f, 28.6f, 3.8f, .4f, marble());
            gable(g, .8f, 9.7f, 42, 5.6f, .3f, marble());
          }
        }
        for (float y : {14.f, 31.f, 49.2f}) cornice(p, T + y - 1.5f, .9f, .45f, marble(1.05f), y > 40);
        if (nr)
          for (float a : {816.f, x1})
            for (float e : {z0, z1}) {
              m.st = st;
              m.bbox({a - .85f, T, e - .85f}, {a + .85f, T + 30, e + .85f});
              m.bbox({a - .6f, T + 30, e - .6f}, {a + .6f, 50, e + .6f});
            }
        for (float a : {816.8f, x1 - .8f})
          for (float e : {z0 + .8f, z1 - .8f}) pinnacle({a, 50, e}, .8f, 3.4f, 6.5f);
        Poly o = ngon(cx, c, 4.5f, 8, PI / 8);
        walls(o, 50, 59, st);
        if (nr)
          for (int i = 0; i < 8; i++) {
            MB g = fr(o[i], o[(i + 1) & 7], 50);
            gothicWindow(g, 1.72f, 1.6f, .75f, 5.4f, 1.6f);
            gable(g, .3f, 3.1f, 7, 4, .25f, marble());
          }
        course(o, 58.6f, .8f, .35f, marble(1.05f));
        Poly q = ngon(cx, c, 4.1f, 8, PI / 8);
        vec3 top{cx, 100, c};
        cone(q, 59.4f, top, marble(.98f));
        if (nr) {
          m.st = marble(1.05f);
          for (int i = 0; i < 8; i++)
            for (int j = 1; j < 17; j++) {
              vec3 e = lerp(vec3{q[i].x, 59.4f, q[i].y}, top, j / 17.5f);
              m.box(e, {.18f, .24f, .18f});
            }
        } else
          m.st = marble();
        m.box({cx, 100.6f, c}, {.14f, 1.5f, .14f});
        m.box({cx, 101.2f, c}, {.14f, .14f, .7f});
      }
      // nave, aisles, buttresses
      const float xa = 826.5f, xb = 928;
      walls(rc(xa, xb, -275, -257), T + 12, 27, st);
      m.st = slate;
      m.quad({xa, 27, -256.4f}, {xb, 27, -256.4f}, {xb, 37, zc}, {xa, 37, zc});
      m.quad({xb, 27, -275.6f}, {xa, 27, -275.6f}, {xa, 37, zc}, {xb, 37, zc});
      if (nr) {
        m.st = S(0x8fa89a, M_METAL, .5f, 0, .2f);
        for (float x = xa + 2; x < xb; x += 1.6f) m.bbox({x, 37, zc - .06f}, {x + .5f, 37.9f, zc + .06f});
      }
      for (float s : {-1.f, 1.f}) {
        float zo = zc + s * 17, zi = zc + s * 9;
        vec2 a{xa, zo}, e{xb, zo};
        if (s < 0) std::swap(a, e);
        wall(a, e, T, 14, st);
        m.st = slate;
        vec3 v[4] = {{xa, 14, zo + s * .5f}, {xb, 14, zo + s * .5f}, {xb, 18.5f, zi}, {xa, 18.5f, zi}};
        m.quad(v[0], v[1], v[2], v[3]);
        if (nr) k.solidBox({xa, 0, std::min(zo, zi)}, {xb, 15, std::max(zo, zi)}, SF_CONCRETE);
        MB g = fr(a, e, T), h = fr({a.x, zi}, {e.x, zi}, 0);
        for (int i = 0; i < 14; i++) {
          float x = 3.6f + i * 7.25f, X = s < 0 ? xb - x : xa + x;
          if (X > 878 && X < 898) continue;
          gothicWindow(g, x, 3.6f, 1.6f, 8.4f, 2.7f);
          gothicWindow(h, x, 19.6f, 1.5f, 23, 2.4f);
          if (nr) {
            float bx = x + 3.62f;
            if (s < 0 ? xb - bx > 898 || xb - bx < 878 : xa + bx < 878 || xa + bx > 898) {
              g.st = st;
              g.bbox({bx - .6f, 0, 0}, {bx + .6f, 7.5f, 1.7f}, 16);
              g.bbox({bx - .55f, 7.5f, 0}, {bx + .55f, 13.4f, 1.1f}, 16);
              vec3 pp = xform(g.X, {bx, 13.4f, .55f});
              pinnacle(pp, .5f, 1.6f, 3.4f);
              h.st = st;
              h.bbox({bx - .45f, 17, 0}, {bx + .45f, 27.6f, .55f}, 16);
              vec3 q2 = xform(h.X, {bx, 27.6f, .1f});
              pinnacle(q2, .4f, 1.2f, 2.6f);
              if (nr) k.solidBox({pp.x - .6f, 0, s < 0 ? zo - 1.7f : zo}, {pp.x + .6f, T + 7, s < 0 ? zo : zo + 1.7f}, SF_CONCRETE, true);
            }
          }
        }
      }
      if (nr) k.solidBox({xa, 0, -275}, {xb, 30, -257}, SF_CONCRETE);
      // transept
      Poly tr = rc(880, 896, -291, -241);
      walls(tr, C, 27, st);
      solidP(tr, 0, 28);
      m.st = slate;
      m.quad({896.4f, 27, -241}, {896.4f, 27, -291}, {888, 37, -291}, {888, 37, -241});
      m.quad({879.6f, 27, -291}, {879.6f, 27, -241}, {888, 37, -241}, {888, 37, -291});
      for (int i : {0, 2}) {
        MB g = fr(tr[i], tr[i + 1], T);
        gable(g, 0, 16, 27 - T, 10, .02f, st);
        gothicWindow(g, 8, 9, 2.6f, 18, 4.6f);
        gothicWindow(g, 3, 9, 1.1f, 15, 2.2f);
        gothicWindow(g, 13, 9, 1.1f, 15, 2.2f);
        Arch d{8, 1.6f, 0, 3.6f, 2.6f, true};
        pane(g, d, .08f, S({1, 1, 1}, M_SIGN, .5f, 0, 1), &tDoor);
        archTrim(g, d, .6f, .6f, marble());
        for (float x : {.6f, 15.4f}) {
          vec3 q = xform(g.X, {x, 0, 0});
          pinnacle(q, .9f, 29, 7);
        }
      }
      pinnacle({888, 35, zc}, 1.1f, 7, 12);
      // apse and lady chapel
      Poly ap = {{928, -257}, {934.5f, -259.6f}, {937, -266}, {934.5f, -272.4f}, {928, -275}};
      Poly ao = {{926, -249}, {936, -253}, {941, -266}, {936, -279}, {926, -283}};
      walls(ao, C, 14, st);
      solidP(ao, 0, 16);
      walls(ap, 14, 27, st);
      cone(ap, 27, {928, 37, zc}, slate);
      m.st = slate;
      for (int i = 0; i < 4; i++) m.quad({ao[i].x, 14, ao[i].y}, {ao[i + 1].x, 14, ao[i + 1].y}, {ap[i + 1].x, 18.5f, ap[i + 1].y}, {ap[i].x, 18.5f, ap[i].y});
      for (int i = 0; i < 4; i++) {
        MB g = fr(ao[i], ao[i + 1], C), h = fr(ap[i], ap[i + 1], 14);
        gothicWindow(g, len(ao[i + 1] - ao[i]) * .5f, 5, 1.7f, 9, 2.6f);
        gothicWindow(h, len(ap[i + 1] - ap[i]) * .5f, 6, 1.3f, 9.4f, 2.4f);
      }
      Poly lc = rc(938, 950, -271, -261);
      walls(lc, C, 13, st);
      solidP(lc, 0, 14);
      m.st = slate;
      m.quad({938, 13, -260.6f}, {950, 13, -260.6f}, {950, 19, zc}, {938, 19, zc});
      m.quad({950, 13, -271.4f}, {938, 13, -271.4f}, {938, 19, zc}, {950, 19, zc});
      {
        MB g = fr({950, -261}, {950, -271}, C);
        gable(g, 0, 10, 12.86f, 6, .02f, st);
        gothicWindow(g, 5, 4, 1.9f, 9, 3.2f);
        for (float x : {.4f, 9.6f}) pinnacle(xform(g.X, {x, 0, 0}), .55f, 14, 4);
      }
      // rectories at the Madison corners, lawns and iron railings
      for (float s : {-1.f, 1.f}) {
        float z0 = s < 0 ? -292.5f : -253, z1 = s < 0 ? -279.5f : -239.5f;
        Poly p = rc(941, 955, z0, z1);
        solidP(p, 0, 14);
        walls(p, C, 14, face(0xb8b2a4, 1), 3 + (int)s, 0);
        cornice(p, 13.2f, .9f, .5f, marble());
        hip(941, 955, z0, z1, 14, 18.5f, 2.6f, slate);
        if (nr) {
          MB g = fr(p[1], p[2], C);
          decal(g, {5.6f, .5f, .06f}, {1.6f, 0, 0}, {0, 2.6f, 0}, tEntry);
          g.st = st;
          g.bbox({5.1f, 0, 0}, {7.7f, .34f, 1.2f}, 16);
          g.bbox({5.0f, 3.2f, 0}, {7.8f, 3.5f, .9f}, 16);
        }
        float zl = zc + s * 21, zr = zc + s * 26.3f;
        m.st = S(0x5a6a34, M_GRASS, .95f);
        paving(812, 878, std::min(zl, zr), std::max(zl, zr), C + .03f, m.st);
        paving(899, 938, std::min(zl, zr), std::max(zl, zr), C + .03f, m.st);
        railings({808, C, zr}, {879, C, zr}, 1.25f, iron());
        railings({898, C, zr}, {940, C, zr}, 1.25f, iron());
        for (int i = 0; i < 7; i++) shrub({816 + i * 9.f, C, zc + s * 23.6f}, 3.4f, i & 1 ? 0x7a6a2c : 0x4a6a2c, i + 40, 70);
      }
      if (nr) {
        flag({809.6f, T, -283}, 9, tFlags[3], .3f);
        flag({809.6f, T, -249}, 9, tFlags[0], .3f);
        for (float z : {-280.f, -252.f}) lantern({811, T, z});
      }
    }

    // ---- the museum: white marble and glass on 53rd, a sculpture garden behind, a sliver of a tower ----
    void moma(const Block &b) {
      street(b);
      const float Z0 = -520.5f, Z1 = -467.5f;
      plain(629, 664, Z0, Z1, 124, 0x35353a, 5, 0x24242a, 71, 9);
      if (nr) ribs(rc(629, 664, Z0, Z1), C + 5.1f, 124, 1.6f, .5f, .4f, S(0x2a2a30, M_STONE, .4f, 0, 1));
      Poly p = rc(670, 742, -491, Z1);
      solidP(p, 0, 30);
      Finish wh = S(0xd8d6d0, M_STONE, .5f, 0, 1);
      lobby(p[0], p[1], C, 5.4f, S(0xb8bcc0, M_METAL, .3f, 0, .8f), 4, false);
      wall(p[1], p[2], C, 30, wh);
      wall(p[3], p[0], C, 30, wh);
      wall({706, Z1}, {742, Z1}, C + 5.4f, 30, wh);
      wall({670, Z1}, {706, Z1}, C + 5.4f, 30, curtain(0x4a5254, 2), 3, 7.8f);
      lid(p, 30, roofing());
      wall({742, -491}, {670, -491}, C, 30, curtain(0x4a5254, 0), 5, 0);
      {
        MB w = fr({670, Z1}, {742, Z1}, 0);
        decal(w, {30, 5.6f, .35f}, {16, 0, 0}, {0, 1.86f, 0}, tMuseum, .1f);
        w.st = S(0xffffff, M_WINDOW, .1f);
        for (int i = 0; i < 4; i++)
          w.quadUV({39, 10.4f + i * 4.6f, .04f}, {70, 10.4f + i * 4.6f, .04f}, {70, 12.4f + i * 4.6f, .04f}, {39, 12.4f + i * 4.6f, .04f},
                   {i * 40.f, .8f, i * 40.f + 31, 2.8f});
        for (int i = 0; i < 3; i++) {
          decal(w, {41 + i * 4.8f, 8.6f, .62f}, {4, 0, 0}, {0, 12.6f, 0}, tBan[i], .03f);
          if (nr) {
            w.st = steel();
            w.bbox({40.8f + i * 4.8f, 21.2f, 0}, {45.2f + i * 4.8f, 21.35f, .7f});
            w.bbox({40.8f + i * 4.8f, 8.4f, 0}, {45.2f + i * 4.8f, 8.55f, .7f});
          }
        }
        // the kidney-shaped canopy
        if (nr) {
          m.st = S(0xe8e6e0, M_PLAIN, .4f);
          Poly c;
          for (int i = 0; i < 22; i++) {
            float a = -TAU * i / 22, r = 1 + .16f * cosf(3 * a);
            c.push_back({688 + cosf(a) * 6 * r, Z1 + 2.2f + sinf(a) * 2.7f * r});
          }
          for (int i = 0; i < 22; i++) {
            vec2 a = c[i], e = c[(i + 1) % 22];
            m.quad({a.x, 3.5f, a.y}, {e.x, 3.5f, e.y}, {e.x, 3.75f, e.y}, {a.x, 3.75f, a.y});
          }
          k.padPoly(c, 3.75f, m.st, Finish(), 0);
          k.padPoly(c, 3.5f, S(0xf4f0e4, M_PLAIN, .5f, .02f), Finish(), 0);
          for (float x : {684.f, 692.f}) cyl({x, C, Z1 + 3.4f}, 3.4f, .1f, .1f, 10, steel(), SF_METAL);
        }
      }
      tower({{rc(672, 700, -510, -491), 176}}, C, curtain(0x5a5f64, 5), S(0x4a4e54, M_METAL, .4f, 0, .4f), 7, 0);
      if (nr)
        for (int i = 1; i < 11; i++) course(rc(672, 700, -510, -491), i * 15.6f, .5f, .12f, S(0x8a5a5a, M_METAL, .4f, 0, .4f));
      plant(674, 698, -508, -493, 176, 3);
      // the garden: marble floor, long pools, a raised terrace, big quiet objects
      Finish fl = S(0xc4c2bc, M_STONE, .5f, 0, 1);
      paving(700, 744, Z0, -491, C + .015f, fl);
      box({700, C, Z0}, {715, 4.2f, Z0 + .5f}, S(0x8a8a88, M_STONE, .8f, 0, 1), SF_CONCRETE);
      box({724, C, Z0}, {744, 4.2f, Z0 + .5f}, S(0x8a8a88, M_STONE, .8f, 0, 1), SF_CONCRETE);
      railings({715, C, Z0 + .2f}, {717.2f, C, Z0 + .2f}, 3, iron());
      railings({721.8f, C, Z0 + .2f}, {724, C, Z0 + .2f}, 3, iron());
      box({743.5f, C, Z0}, {744, 4.2f, -491}, S(0x8a8a88, M_STONE, .8f, 0, 1), SF_CONCRETE);
      pool({704, C, -506}, {719, C + .34f, -502}, "Garden Pool", 0x9a9890, .4f);
      pool({722, C, -514}, {732, C + .34f, -510}, "Garden Pool", 0x9a9890, .4f);
      paving(734, 743.5f, -518, -493, C + .68f, fl);
      if (nr) k.solidBox({734, 0, -518}, {743.5f, C + .68f, -493}, SF_CONCRETE);
      box({734, C, -518}, {734.2f, C + .68f, -493}, granite(0x9a9890), -1, false, 4);
      stairs({732.7f, C, -500}, 0, 8, 4, .17f, .325f, S(0xb8b6b0, M_STONE, .6f, 0, 1), 1, 1);
      if (nr) {
        k.rail({{734, C + .68f, -518}, {734, C + .68f, -504.6f}}, SF_CONCRETE, "Museum Ledge");
      }
      ledge({706, C, -497.4f}, {716, C + .45f, -496.6f}, "Museum Ledge", 0x9a9890);
      ledge({722, C, -497.4f}, {730, C + .36f, -496.4f}, "Museum Ledge", 0x9a9890);
      stabile({711, C, -513}, 4.6f, 0xd8301f);
      {
        m.st = S(0x5a3424, M_METAL, .7f);
        vec3 q{727, C + .24f, -512};
        box({725.4f, C, -513.6f}, {728.6f, C + .5f, -510.4f}, granite(0x55524e));
        m.st = S(0x6a3a26, M_METAL, .75f);
        m.cyl(q + vec3{0, .3f, 0}, q + vec3{0, 2, 0}, 1.7f, .02f, 4);
        m.cyl(q + vec3{0, 1.9f, 0}, q + vec3{0, 6.8f, 0}, .06f, .72f, 4);
      }
      {
        m.st = bronze();
        box({738.2f, C + .68f, -512.8f}, {739.8f, C + 1.0f, -511.2f}, granite());
        m.st = bronze();
        hoop({739, C + 2.8f, -512}, {.7f, 0, .7f}, {0, 1, 0}, 1.5f, .36f, 32);
        figure({739.4f, C + 1.1f, -497}, PI, 1.5f, bronze(), seated());
        box({738.4f, C + .68f, -498}, {739.9f, C + 1.7f, -496}, granite());
      }
      for (vec2 q : {vec2{703, -494}, vec2{720, -494}, vec2{729, -505}, vec2{707, -517}, vec2{741.8f, -504}})
        shrub({q.x, C, q.y}, 5.2f, q.x > 725 ? 0xd8a02a : 0xc8b43a, (int)q.x, 120);
      for (int i = 0; i < 4; i++) bench_(709 + i * 6.f, -492.2f, 0);
      // the little gothic church on the corner of Fifth and its tower
      Finish st = S(0xb0a68e, M_STONE, .85f, 0, .4f);
      Poly n = rc(748, 779, -489, -479);
      walls(n, C, 19, st);
      solidP(n, 0, 20);
      m.st = S(0x4a4e4c, M_ROOF, .8f);
      m.quad({748, 19, -478.6f}, {779, 19, -478.6f}, {779, 27, -484}, {748, 27, -484});
      m.quad({779, 19, -489.4f}, {748, 19, -489.4f}, {748, 27, -484}, {779, 27, -484});
      {
        MB w = fr({779, -479}, {779, -489}, C);
        gable(w, 0, 10, 18.86f, 8, .02f, st);
        gothicWindow(w, 5, 7.5f, 2.6f, 13.5f, 4);
        Arch d{5, 1.5f, 0, 3.4f, 2.2f, true};
        pane(w, d, .08f, S({1, 1, 1}, M_SIGN, .5f, 0, 1), &tDoor);
        archTrim(w, d, .5f, .5f, st);
      }
      Poly t = rc(767.5f, 779, -479, Z1);
      walls(t, C, 42, st);
      solidP(t, 0, 42);
      lid(t, 42, roofing());
      for (int i : {0, 1, 3}) {
        MB w = fr(t[i], t[(i + 1) & 3], C);
        gothicWindow(w, 5.75f, 9, 1.5f, 15, 2.6f);
        gothicWindow(w, 3.4f, 28, 1.1f, 35, 2.2f);
        gothicWindow(w, 8.1f, 28, 1.1f, 35, 2.2f);
      }
      cornice(t, 25, .8f, .4f, st);
      cornice(t, 40.6f, 1, .5f, st);
      for (int i = 0; i < 4; i++) {
        m.st = st;
        m.bbox({t[i].x - .9f, C, t[i].y - .9f}, {t[i].x + .9f, 45, t[i].y + .9f}, 4);
        cone(rc(t[i].x - .9f, t[i].x + .9f, t[i].y - .9f, t[i].y + .9f), 45, {t[i].x, 48.5f, t[i].y}, st);
      }
      Poly ai = rc(748, 767.5f, -479, Z1);
      walls(ai, C, 11, st);
      solidP(ai, 0, 11);
      lid(ai, 11, roofing());
      {
        MB w = fr({748, Z1}, {767.5f, Z1}, C);
        for (int i = 0; i < 4; i++) gothicWindow(w, 2.6f + i * 4.8f, 3, 1.2f, 6.4f, 2);
      }
      plain(746, 779, Z0, -492, 68, 0xb8a88a, 1, 0xc8bca2, 73, 6);
    }
    // Red steel plates bolted into an arching beast.
    void stabile(vec3 p, float h, unsigned c) {
      m.st = S(c, M_CARPAINT, .5f);
      auto plate = [&](vec3 a, vec3 b, vec3 d) {
        vec3 n = norm(cross(b - a, d - a)) * .05f;
        uint32_t i = m.vert(p + a * h + n, n, {0, 0});
        m.vert(p + b * h + n, n, {1, 0});
        m.vert(p + d * h + n, n, {0, 1});
        m.tri(i, i + 1, i + 2);
      };
      plate({-.55f, 0, .1f}, {-.35f, 0, .12f}, {.05f, 1, 0});
      plate({.5f, 0, -.35f}, {.66f, 0, -.3f}, {0, .95f, .02f});
      plate({.4f, 0, .5f}, {.6f, 0, .42f}, {0, .92f, 0});
      plate({-.35f, 0, -.5f}, {-.15f, 0, -.55f}, {.03f, .9f, 0});
      plate({-.42f, .3f, .11f}, {.5f, .3f, .3f}, {.03f, .98f, .02f});
      plate({-.2f, .35f, -.42f}, {.5f, .32f, -.25f}, {0, .9f, 0});
      if (nr)
        for (vec2 q : {vec2{-.45f, .1f}, vec2{.58f, -.32f}, vec2{.5f, .46f}, vec2{-.25f, -.52f}})
          k.solid(SOL_CYL, p + vec3{q.x * h, 0, q.y * h}, {.3f, 0, .3f}, 0, p.y, p.y + 2.2f, p.y + 2.2f, SF_METAL, true);
    }
    // ---- Grand Terminal, the raised drive round it, and the slab tower at its back ----
    static constexpr float DK = 6.4f;  // height of the raised roadway
    // Straight wedge of roadway from height ya to yb along +z or -z, with parapets that slope with it.
    void rampLeg(float x0, float x1, float z0, float z1, float ya, float yb, bool wallW, bool wallE) {
      m.st = S(0x3a3a3c, M_ASPHALT, .9f);
      m.quad({x0, ya, z0}, {x0, yb, z1}, {x1, yb, z1}, {x1, ya, z0});
      m.st = lime();
      m.quad({x0, 0, z1}, {x1, 0, z1}, {x1, yb, z1}, {x0, yb, z1});
      if (nr) {
        k.solid(SOL_WEDGE, {(x0 + x1) * .5f, 0, (z0 + z1) * .5f}, {(z1 - z0) * .5f, 0, (x1 - x0) * .5f}, PI / 2, 0, ya, yb, SF_ASPHALT);
        m.st = S(0xe8b52a, M_PAINT, .7f);
        float c = (x0 + x1) * .5f;
        for (float s : {-.12f, .12f})
          m.quad({c + s - .05f, ya + .012f, z0}, {c + s - .05f, yb + .012f, z1}, {c + s + .05f, yb + .012f, z1}, {c + s + .05f, ya + .012f, z0});
      }
      for (int e = 0; e < 2; e++) {
        if (!(e ? wallE : wallW)) continue;
        float a = e ? x1 - .3f : x0 - .1f, b = a + .4f;
        m.st = lime();
        vec3 v[8] = {{a, 0, z0}, {b, 0, z0}, {b, 0, z1}, {a, 0, z1}, {a, ya + 1, z0}, {b, ya + 1, z0}, {b, yb + 1, z1}, {a, yb + 1, z1}};
        m.quad(v[0], v[3], v[7], v[4]);
        m.quad(v[2], v[1], v[5], v[6]);
        m.quad(v[4], v[7], v[6], v[5]);
        m.quad(v[1], v[0], v[4], v[5]);
        if (nr) {
          k.solid(SOL_WEDGE, {(a + b) * .5f, 0, (z0 + z1) * .5f}, {(z1 - z0) * .5f, 0, .2f}, PI / 2, 0, ya + 1, yb + 1, SF_CONCRETE, true);
          k.rail({{a + .2f, ya + 1, z0}, {a + .2f, yb + 1, z1}}, SF_CONCRETE, "Viaduct Wall");
        }
      }
    }
    void deckBox(float x0, float x1, float z0, float z1, bool beams = false) {
      box({x0, DK - .9f, z0}, {x1, DK - .02f, z1}, S(0x9a9282, M_STONE, .8f, 0, 1), -1, false, 8);
      paving(x0, x1, z0, z1, DK, S(0x3a3a3c, M_ASPHALT, .9f));
      if (nr) k.solidBox({x0, DK - .9f, z0}, {x1, DK, z1}, SF_ASPHALT);
      if (beams && nr)
        for (float x = x0 + .8f; x < x1; x += 2.8f) box({x - .18f, DK - 1.5f, z0}, {x + .18f, DK - .9f, z1}, S(0x3f5a50, M_METAL, .6f, 0, .1f), -1, false, 8);
    }
    void terminal(const Block &b) {
      keep = {{1152, 1175, 226, 372}, {1290, 1313, 226, 372}, {1185, 1282, 297, 311}, {1150, 1163, 340, 372}};
      street(b);
      Finish st = S(0xc4b89e, M_STONE, .75f, 0, .9f), dk = S(0xa89c84, M_STONE, .8f, 0, 1), cu = verdigris(), wn = curtain(0x3a3226, 1);
      const float cx = 1233.5f, W0 = 1159, W1 = 1172, E0 = 1295, E1 = 1308;
      const bool south = b.n == 42;
      if (!south) {
        slabTower(st, dk);
        return;
      }
      // street level: shops under the roadway, the main doors in the middle of the 42nd Street side
      Poly p = rc(1161, 1306, 316, 362);
      solidP(p, 0, DK - .9f);
      lid(p, DK - .95f, roofing());
      shopRow(p[3], p[0], C, DK - .9f, 0xb8ac94, 17, 2);
      shopRow(p[1], p[2], C, DK - .9f, 0xb8ac94, 29, 1);
      shopRow(p[0], {cx - 14, 362}, C, DK - .9f, 0xb8ac94, 37, 1);
      shopRow({cx + 14, 362}, p[1], C, DK - .9f, 0xb8ac94, 43, 2);
      wall(p[2], p[3], C, DK - .9f, dk);
      {
        MB w = fr({cx - 14, 362}, {cx + 14, 362}, C);
        w.st = st;
        w.quad({0, 0, 0}, {28, 0, 0}, {28, 5.4f, 0}, {0, 5.4f, 0});
        for (int i = 0; i < 5; i++) {
          float x = 1.6f + i * 5;
          decal(w, {x, 0, .06f}, {3, 0, 0}, {0, 4, 0}, tEntry, .02f);
          if (nr) {
            w.st = bronze();
            w.bbox({x - .3f, 0, 0}, {x, 4.3f, .3f}, 16);
            w.bbox({x + 3, 0, 0}, {x + 3.3f, 4.3f, .3f}, 16);
            w.bbox({x - .3f, 4, 0}, {x + 3.3f, 4.4f, .5f}, 16);
          }
        }
        if (nr) {
          w.st = bronze();
          w.bbox({1, 4.45f, 0}, {27, 4.7f, 4.6f});
          w.st = lit(0xffdca0, .22f);
          for (int i = 0; i < 12; i++) w.box({2 + i * 2.2f, 4.43f, 3}, {.2f, .02f, .2f});
        }
        decal(w, {6, 4.72f, 4.62f}, {16, 0, 0}, {0, .72f, 0}, tTerm, .05f);
      }
      for (float z : {317.f, 340.f})
        for (float x : {1161.f, 1306.f})
          if (nr) k.prop(PR_TRASH, {x + (x < 1200 ? -1.4f : 1.4f), C, z});
      // the deck: up the west side, across the front, down the east side
      deckBox(W0, W1, 304, 316, true);
      deckBox(E0, E1, 304, 316, true);
      deckBox(W0, W1, 316, 353);
      deckBox(E0, E1, 316, 353);
      deckBox(W0, E1, 353, 364);
      for (float e : {-1.f, 1.f}) {
        float a = e < 0 ? 1169 : 1295, c = e < 0 ? 1172 : 1298;
        box({a, DK, 304}, {c, DK + C, 353}, S(0xb4aca0, M_STONE, .8f, 0, 1), SF_CONCRETE, true, 4);
      }
      box({1172, DK, 353}, {1295, DK + C, 355.6f}, S(0xb4aca0, M_STONE, .8f, 0, 1), SF_CONCRETE, true, 4);
      if (nr) {
        for (float x : {1163.4f, 1163.65f, 1303.4f, 1303.65f}) {
          m.st = S(0xe8b52a, M_PAINT, .7f);
          m.quad({x, DK + .012f, 352}, {x + .1f, DK + .012f, 352}, {x + .1f, DK + .012f, 304}, {x, DK + .012f, 304});
        }
        for (float z : {359.7f, 359.95f}) {
          m.st = S(0xe8b52a, M_PAINT, .7f);
          m.quad({1168, DK + .012f, z + .1f}, {1299, DK + .012f, z + .1f}, {1299, DK + .012f, z}, {1168, DK + .012f, z});
        }
      }
      Finish par = S(0xbcb096, M_STONE, .7f, 0, 1);
      balustrade({W0, DK, 304}, {W0, DK, 341.6f}, 1, par, true, "Viaduct Wall");
      balustrade({E1, DK, 364}, {E1, DK, 304}, 1, par, true, "Viaduct Wall");
      balustrade({1166, DK, 364}, {E1, DK, 364}, 1, par, true, "Viaduct Wall");
      balustrade({1172, DK, 316}, {1172, DK, 304}, 1, par);
      balustrade({1295, DK, 304}, {1295, DK, 316}, 1, par);
      if (nr)
        for (int i = 0; i < 15; i++)
          if (fabsf(1166 + i * 10 - cx) > 6) lantern({1166.6f + i * 10, DK + .9f, 364}, 2.8f);
      stub();
      // the terminal: three great arched windows between paired columns
      const float y0 = DK + C, H = 30;
      Poly t = rc(1172, 1295, 316, 353);
      solidP(t, DK, H);
      MB w = fr({1172, 353}, {1295, 353}, 0);
      auto lx = [&](float x) { return x - 1172; };
      for (int i = -1; i <= 1; i++) {
        Arch a{lx(cx + i * 20), 6, y0 + 1.4f, 18.4f, 6};
        arched(w, lx(cx + i * 20 - 10), lx(cx + i * 20 + 10), y0, 26, a, 1.6f, st, dk);
        pane(w, a, -1.6f, wn, nullptr, 64.f * (3 + i));
        if (nr) {
          archTrim(w, a, .7f, .35f, S(0xd0c4a8, M_STONE, .7f, 0, 1));
          w.st = S(0x3f5a50, M_METAL, .5f, 0, .2f);
          for (int j = 1; j < 6; j++) {
            float X = a.cx - 6 + j * 2, dx = X - a.cx;
            w.bbox({X - .12f, a.sill, -1.6f}, {X + .12f, 18.4f + sqrtf(36 - dx * dx), -1.3f}, 16);
          }
          for (float y : {11.f, 14.7f, 18.4f}) w.bbox({a.cx - 6, y - .14f, -1.6f}, {a.cx + 6, y + .14f, -1.25f}, 16);
          w.st = st;
          w.bbox({a.cx - .8f, 24.0f, 0}, {a.cx + .8f, 26, .9f}, 16);
          decal(w, {a.cx - 1.9f, y0, -1.5f}, {3.8f, 0, 0}, {0, 3.6f, 0}, tEntry, .02f);
        }
      }
      for (int i = 0; i < 4; i++) {
        float x = cx + (i - 1.5f) * 20;
        box({x - 3.1f, y0, 352.6f}, {x + 3.1f, y0 + 1.6f, 355.4f}, dk, SF_CONCRETE, true, 4);
        for (float e : {-1.55f, 1.55f}) column({x + e, y0 + 1.6f, 354.3f}, 17.6f, .92f, st, true);
        box({x - 3, 25.6f, 352.8f}, {x + 3, 27.8f, 355.5f}, st);
      }
      for (float e : {-1.f, 1.f}) {
        float a = e < 0 ? 0 : lx(cx + 30), c = e < 0 ? lx(cx - 30) : 123;
        w.st = st;
        w.quad({a, y0, 0}, {c, y0, 0}, {c, 26, 0}, {a, 26, 0});
        int n = 5;
        for (int i = 0; i < n; i++) {
          float x = lerp(a, c, (i + .5f) / n) + e * 1.2f;
          Arch g{x, 1.7f, y0 + 1.4f, 11.4f, 1.7f};
          pane(w, g, .05f, wn, nullptr, i * 20.f);
          archTrim(w, g, .4f, .3f, st);
          w.st = wn;
          w.quadUV({x - 1.5f, 17.2f, .05f}, {x + 1.5f, 17.2f, .05f}, {x + 1.5f, 23.6f, .05f}, {x - 1.5f, 23.6f, .05f}, {i * 20.f, 0, i * 20.f + 3.2f, 7.8f});
          if (nr) {
            w.st = st;
            w.bbox({x - 1.9f, 16.7f, 0}, {x + 1.9f, 17.2f, .5f}, 16);
            w.bbox({x - 2, 23.6f, 0}, {x + 2, 24.1f, .6f}, 16);
          }
        }
        if (nr)
          for (int i = 0; i <= n; i++) {
            float x = clampf(lerp(a, c, (float)i / n) + e * 1.2f, a + .6f, c - .6f);
            w.st = st;
            w.bbox({x - .55f, y0, 0}, {x + .55f, 26, .5f}, 16);
          }
      }
      w.st = st;
      w.quad({0, 26, 0}, {123, 26, 0}, {123, H, 0}, {0, H, 0});
      for (int i : {1, 3}) {
        MB g = fr(t[i], t[(i + 1) & 3], 0);
        for (int j = 0; j < 3; j++) {
          Arch a{6.6f + j * 11.9f, 3.2f, y0 + 1.6f, 16, 3.2f};
          arched(g, j * 12.33f, (j + 1) * 12.33f, y0, H, a, .9f, st, dk);
          pane(g, a, -.9f, wn, nullptr, 64.f * j);
          archTrim(g, a, .5f, .3f, st);
        }
      }
      wall(t[2], t[3], DK, H, face(0xc4b89e, 1), 3, 6.8f);
      cornice(t, 27.6f, 2.6f, 1.5f, st);
      {
        MB q = fr({cx - 13, 355.52f}, {cx + 13, 355.52f}, 0);
        q.st = st;
        q.bbox({-19, 25.7f, -2}, {45, 27.9f, -.05f});
        decal(q, {0, 25.75f, .02f}, {26, 0, 0}, {0, 2.1f, 0}, tTerm);
      }
      lid(t, H, roofing());
      balustrade({1173, H, 352.4f}, {cx - 9, H, 352.4f}, 1.2f, st, false);
      balustrade({cx + 9, H, 352.4f}, {1294, H, 352.4f}, 1.2f, st, false);
      hip(1194, 1273, 319, 348, H, H + 11, 13, cu);
      if (nr) {
        m.st = verdigris(.85f);
        for (float x = 1207; x < 1261; x += 2.2f) m.bbox({x - .05f, H + 11, 333.2f}, {x + .05f, H + 11.5f, 333.8f});
      }
      for (float e : {-1.f, 1.f}) hip(e < 0 ? 1174 : 1276, e < 0 ? 1192 : 1293, 320, 346, H, H + 6, 6, cu);
      {  // clock and the messenger with his two companions, facing down Park Avenue
        box({cx - 8.4f, H, 348.5f}, {cx + 8.4f, H + 2.2f, 354.6f}, st);
        box({cx - 3, H + 2.2f, 349}, {cx + 3, H + 5.4f, 353.2f}, st);
        MB q = fr({cx - 3, 353.25f}, {cx + 3, 353.25f}, H);
        q.st = gold();
        q.cyl({3, 4.4f, -.4f}, {3, 4.4f, .25f}, 2.15f, 2.15f, nr ? 28 : 10);
        decal(q, {1, 2.4f, .28f}, {4, 0, 0}, {0, 4, 0}, tClock, .06f);
        Finish g = S(0xb8ad94, M_STONE, .8f, 0, .1f);
        figure({cx, H + 6.4f, 351.6f}, PI / 2, 3.3f, g,
               {{0, .95f, 0},
                {.05f, 1.36f, 0},
                {.10f, 1.70f, 0},
                {.10f, 1.02f, -.44f},
                {-.02f, 1.18f, -.36f},
                {.34f, 1.82f, .62f},
                {.10f, 1.52f, .46f},
                {.12f, .52f, -.10f},
                {.02f, .06f, -.12f},
                {.04f, .50f, .13f},
                {-.14f, .08f, .16f}});
        figure({cx - 5, H + 2.2f, 351.6f}, PI / 2 + .5f, 3.1f, g, seated(), true);
        figure({cx + 5, H + 2.2f, 351.6f}, PI / 2 - .5f, 3.1f, g, seated(), true);
        for (float e : {-1.f, 1.f}) {
          m.st = g;
          for (int i = 0; i < (nr ? 5 : 1); i++) {
            vec3 a{cx + e * .5f, H + 10.2f, 350.6f}, c{cx + e * (3.6f - i * .5f), H + 13.2f - i * 1.0f, 350.4f};
            m.quad(a, a + vec3{0, -.8f, 0}, c + vec3{0, -1.2f, 0}, c);
          }
        }
      }
      {
        vec3 q{cx, y0, 356.6f};
        box(q + vec3{-1.1f, -C, -1.1f}, q + vec3{1.1f, 2.1f, 1.1f}, granite(0x6a6a66), SF_CONCRETE);
        figure(q + vec3{0, 2.1f, 0}, PI / 2, 1.65f, bronze(), standing());
      }
      if (nr) {
        flag({cx - 28, H, 352.6f}, 9, tFlags[0], .3f);
        flag({cx + 28, H, 352.6f}, 9, tFlags[7], .3f);
      }
      // the concourse carried over 43rd Street; this half reaches the middle of the road
      overpass(304, 316);
    }
    void overpass(float z0, float z1) {  // building across the street, seen from below as a lit tunnel
      Finish st = S(0xc4b89e, M_STONE, .75f, 0, .9f);
      const float x0 = 1190, x1 = 1277, y0 = 6.2f, y1 = 26;
      for (float x : {x0, x1}) {
        MB w = x == x0 ? fr({x, z0}, {x, z1}, 0) : fr({x, z1}, {x, z0}, 0);
        w.st = st;
        w.quad({0, y0, 0}, {z1 - z0, y0, 0}, {z1 - z0, y1, 0}, {0, y1, 0});
        Arch a{6, 3.4f, 10, 17, 3.4f};
        pane(w, a, .06f, curtain(0x3a3226, 1));
        archTrim(w, a, .5f, .35f, st);
        w.st = S(0xa89c84, M_STONE, .8f, 0, 1);
        w.bbox({0, y0 - .5f, -.2f}, {z1 - z0, y0 + .5f, .35f});
        if (nr) decal(w, {4.6f, y0 - .42f, .38f}, {2.6f, 0, 0}, {0, .9f, 0}, tLow);
      }
      m.st = S(0x8a8272, M_STONE, .8f, 0, 1);
      m.quad({x0, y0, z0}, {x1, y0, z0}, {x1, y0, z1}, {x0, y0, z1});
      paving(x0, x1, z0, z1, y1, roofing());
      if (nr) k.solidBox({x0, y0, z0}, {x1, y1, z1}, SF_CONCRETE);
      float zk = z0 > 300 ? 310.8f : 297.2f;
      m.st = verdigris();
      float zr = z0 > 300 ? 316 : 292;
      m.quad({x0, y1, zr}, {x1, y1, zr}, {x1, y1 + 6, 304}, {x0, y1 + 6, 304});
      for (float x = x0 + 5; x < x1; x += 11) {
        box({x - .5f, 0, zk - .4f}, {x + .5f, y0, zk + .4f}, S(0xa89c84, M_STONE, .8f, 0, 1), SF_CONCRETE, false, 12);
        if (nr) {
          m.st = lit(0xffd9a0, .35f);
          m.bbox({x + 3.5f, y0 - .1f, z0 > 300 ? 306.f : 299.f}, {x + 7.5f, y0 - .02f, z0 > 300 ? 306.4f : 299.4f});
          m.st = S(0xa89c84, M_STONE, .8f, 0, 1);
          m.bbox({x - .35f, y0 - .55f, z0}, {x + .35f, y0, z1}, 8);
        }
      }
    }
    // The viaduct was never finished on this side: a skewed stub of roadway ends in mid-air over 42nd Street, and somebody has left a ramp on it.
    void stub() {
      const float yaw = 1.905f;
      vec3 d = yawDir(yaw), s{-d.z, 0, d.x}, o{1164.6f, DK, 337};
      const float L0 = 6.3f, L1 = 34, hw = 3.7f;
      auto P = [&](float a, float e, float y) { return o + d * a + s * e + vec3{0, y, 0}; };
      Finish st = S(0x9a9282, M_STONE, .8f, 0, 1);
      m.st = S(0x3a3a3c, M_ASPHALT, .9f);
      m.quad(P(L0, hw, .006f), P(L1, hw, .006f), P(L1, -hw, .006f), P(L0, -hw, .006f));
      m.st = st;
      m.quad(P(L0, -hw, -.9f), P(L1, -hw, -.9f), P(L1, hw, -.9f), P(L0, hw, -.9f));
      for (float e : {-hw, hw}) m.quad(P(L0, e, -.9f), P(L1, e, -.9f), P(L1, e, 0), P(L0, e, 0));
      m.quad(P(L1, hw, -.9f), P(L1, -hw, -.9f), P(L1, -hw, 0), P(L1, hw, 0));
      cyl({1156.4f, C, 361.5f}, DK - 1, .7f, .7f, 14, st, SF_CONCRETE);
      if (!nr) {
        wheelRamp(P(L1 - 2.6f, 0, 0), yaw, 5.2f, 5, 1.05f);
        return;
      }
      k.solid(SOL_BOX, P((L0 + L1) * .5f, 0, 0), {(L1 - L0) * .5f, 0, hw}, yaw, DK - .9f, DK, DK, SF_ASPHALT);
      vec3 r = P(L1 - 2.6f, 0, 0);
      k.kicker(r.x, r.z, yaw, 2.6f, 2.5f, 1.05f, DK);
      for (float e : {-hw + .15f, hw - .15f}) {
        vec3 a = P(e < 0 ? 24 : 26, e, 0), c = P(L1, e, 0);
        m.st = st;
        vec3 u{0, .8f, 0}, z = s * .15f;
        m.quad(a - z, c - z, c - z + u, a - z + u);
        m.quad(c + z, a + z, a + z + u, c + z + u);
        m.quad(a + z + u, a - z + u, c - z + u, c + z + u);
        m.quad(c + z, c - z, c - z + u, c + z + u);
        k.solid(SOL_BOX, (a + c) * .5f, {len(c - a) * .5f, 0, .15f}, yaw, DK - .9f, DK + .8f, DK + .8f, SF_CONCRETE, true);
      }
      Rng q(9);
      m.st = S(0x6a3a22, M_METAL, .8f);
      for (int i = 0; i < 15; i++) {
        vec3 a = P(L1 - .1f, -hw + .4f + i * .5f, -.25f - .3f * (i & 1));
        m.cyl(a, a + d * q.r(.4f, 1.3f) + vec3{0, q.r(-.35f, .1f), 0} + s * q.r(-.15f, .15f), .018f, .018f, 4, false);
      }
      for (int i = 0; i < 5; i++) {
        vec3 a = P(L1 - .2f, -hw + .3f + i * 1.8f, -.5f);
        m.st = st;
        m.roundBox(a, {q.r(.2f, .5f), q.r(.2f, .4f), q.r(.3f, .7f)}, .08f);
      }
      // barricades across most of it: somebody has already pushed one aside, which leaves room for a car
      for (float e : {-2.9f, -1.0f}) k.prop(PR_SAWHORSE, P(13.4f, e, 0), yaw + PI / 2);
      k.prop(PR_SAWHORSE, P(16.8f, 3.3f, 0), yaw + .12f);
      for (float e : {-3.3f, -1.6f, 3.45f}) k.prop(PR_CONE, P(12, e, 0));
      {
        MB w = fr({P(12.6f, -3.1f, 0).x, P(12.6f, -3.1f, 0).z}, {P(12.6f, -.1f, 0).x, P(12.6f, -.1f, 0).z}, DK);
        decal(w, {2.9f, 1, -.05f}, {-2.9f, 0, 0}, {0, .88f, 0}, tClosed);
        w.st = iron();
        for (float x : {.2f, 2.6f}) w.bbox({x, 0, -.04f}, {x + .06f, 1.9f, .02f});
        decal(w, {0, 1, .03f}, {2.9f, 0, 0}, {0, .88f, 0}, tClosed);
      }
    }
    void slabTower(Finish st, Finish dk) {
      // the ramps climb from 44th Street on both sides and leave over 43rd
      struct Leg {
        float z0, z1, a, b;
      };
      for (Leg g : {Leg{239, 249, C, .80f}, Leg{249, 288, .80f, 5.75f}, Leg{288, 298, 5.75f, DK}}) {
        rampLeg(1159, 1168, g.z0, g.z1, g.a, g.b, true, true);
        rampLeg(1299, 1308, g.z0, g.z1, g.a, g.b, true, true);
      }
      for (float x : {1159.f, 1295.f}) deckBox(x, x + 13, 298, 304, true);
      Finish par = S(0xbcb096, M_STONE, .7f, 0, 1);
      balustrade({1159, DK, 298}, {1159, DK, 304}, 1, par, true, "Viaduct Wall");
      balustrade({1308, DK, 304}, {1308, DK, 298}, 1, par, true, "Viaduct Wall");
      balustrade({1172, DK, 304}, {1172, DK, 298}, 1, par);
      balustrade({1295, DK, 298}, {1295, DK, 304}, 1, par);
      balustrade({1172, DK, 298}, {1168, DK, 298}, 1, par);
      balustrade({1299, DK, 298}, {1295, DK, 298}, 1, par);
      // tower base, arcaded, with the concourse coming in from the south
      Poly p = rc(1176, 1291, 245, 292);
      solidP(p, 0, 26);
      lobby(p[2], p[3], C, 6.8f, S(0xb8bcc0, M_METAL, .3f, 0, .8f), 6);
      wall(p[0], p[1], C, 6.9f, dk);
      for (int i : {1, 3}) wall(p[i], p[(i + 1) & 3], C, 6.9f, st);
      walls(p, 6.9f, 26, face(0xa8a090, 4), 9, 6.8f);
      lid(p, 26, roofing());
      parapet(p, 26, 1.2f, st);
      if (nr)
        for (int i = 0; i < 18; i++) {
          float x = 1178 + i * 6.6f;
          box({x - .5f, C, 243.6f}, {x + .5f, 7.6f, 245}, st, SF_CONCRETE, true);
        }
      const float x0 = 1188, x1 = 1279, z0 = 250, z1 = 286;
      auto oct = [&](float i) {
        return Poly{{x0 + 25, z1 - i}, {x1 - 25, z1 - i}, {x1 - i, z1 - 11}, {x1 - i, z0 + 11},
                    {x1 - 25, z0 + i}, {x0 + 25, z0 + i}, {x0 + i, z0 + 11}, {x0 + i, z1 - 11}};
      };
      Poly o = oct(0), in = oct(1.6f);
      Finish f = face(0xb0aa9c, 4), t = S(0xb4aea0, M_STONE, .7f, 0, 1);
      float ys[] = {26, 108, 115, 196, 203, 233};
      for (int i = 0; i < 5; i++) {
        if (i % 2) {
          walls(in, ys[i], ys[i + 1], S(0x2a2a2a, M_CORRUGATE, .7f));
          if (nr) ribs(o, ys[i], ys[i + 1], 3.2f, .7f, 0, t);
        } else {
          walls(o, ys[i], ys[i + 1], f, i * 3 + 2, ys[i] - 26 + 6.8f);
          if (nr) ribs(o, ys[i], ys[i + 1], 3.2f, .5f, .35f, t);
        }
      }
      walls(o, 233, 246, t);
      solidP(o, 26, 246);
      lid(o, 246, roofing());
      for (float y : {107.4f, 114.8f, 195.4f, 202.8f, 232.6f, 245.f}) course(o, y, 1.1f, .5f, t);
      for (int i : {0, 4}) {
        MB w = fr(o[i], o[i + 1], 234);
        float L = len(o[i + 1] - o[i]);
        decal(w, {(L - 40) * .5f, 3.4f, .3f}, {40, 0, 0}, {0, 5.2f, 0}, tTrans, .25f);
      }
      plant(1200, 1262, 256, 280, 246, 7);
      {
        m.st = S(0x55585a, M_PLAIN, .8f);
        m.cyl({1266, 246, 268}, {1266, 247.2f, 268}, 8, 8, nr ? 28 : 8);
        if (nr) {
          m.st = S(0xf2c21a, M_PLAIN, .6f);
          hoop({1266, 247.25f, 268}, {1, 0, 0}, {0, 0, 1}, 6.6f, .12f, 32);
          for (float x : {-1.6f, 1.6f}) m.box({1266 + x, 247.24f, 268}, {.3f, .03f, 2.4f});
          m.box({1266, 247.24f, 268}, {1.4f, .03f, .3f});
        }
      }
      if (nr) {
        bed({1173.4f, C, 249}, {1175.4f, C + .5f, 262}, "Planter Ledge", 3, .2f);
        bed({1292, C, 249}, {1294, C + .5f, 262}, "Planter Ledge", 4, .2f);
        flag({1180, C, 241}, 9, tFlags[5], .2f);
        flag({1287, C, 241}, 9, tFlags[9], .2f);
      }
      overpass(292, 304);
    }

    // ---- the gatehouse: an ornate tower sitting astride Park Avenue, traffic running through its base ----
    // Each side of the avenue is its own tile and builds its own half of the base; the western one also carries the tower.
    void gate(const Block &b) {
      street(b);
      const bool west = b.i == AMAD;
      const float cx = 1144, z0 = 90, z1 = 138, H = 62;
      Finish st = S(0xc2b28e, M_STONE, .75f, 0, .9f), dk = S(0xa89a78, M_STONE, .8f, 0, 1), f = face(0xc2b28e, 1);
      auto X = [&](float u) { return west ? cx - u : cx + u; };
      for (float z : {z1, z0}) {  // both street fronts: a carriage arch, a footway arch, then shops
        bool so = z == z1;
        float a = std::min(X(0), X(48)), e = std::max(X(0), X(48));
        MB w = so ? fr({a, z}, {e, z}, 0) : fr({e, z}, {a, z}, 0);
        auto lx = [&](float u) {
          float x = X(u);
          return so ? x - a : e - x;
        };
        auto rng = [&](float u, float v) {
          float p = lx(u), q = lx(v);
          return vec2{std::min(p, q), std::max(p, q)};
        };
        vec2 r1 = rng(0, 11.4f), r2 = rng(11.4f, 16), r3 = rng(16, 48);
        arched(w, r1.x, r1.y, 0, 11, {lx(5.9f), 4.7f, 0, 5.4f, 3.6f}, 24, st, dk);
        arched(w, r2.x, r2.y, 0, 11, {lx(13.8f), 1.6f, 0, 4.2f, 1.6f}, 24, st, dk);
        archTrim(w, {lx(5.9f), 4.7f, 0, 5.4f, 3.6f}, .7f, .4f, st);
        archTrim(w, {lx(13.8f), 1.6f, 0, 4.2f, 1.6f}, .4f, .3f, st);
        vec3 s0 = xform(w.X, {r3.x, 0, 0}), s1 = xform(w.X, {r3.y, 0, 0});
        shopRow({s0.x, z}, {s1.x, z}, C, 6.8f, 0xb8a884, so ? 19 : 23);
        w.st = st;
        w.quad({r3.x, 6.8f, 0}, {r3.y, 6.8f, 0}, {r3.y, 11, 0}, {r3.x, 11, 0});
        wall({so ? a : e, z}, {so ? e : a, z}, 11, H, f, 5, 10.2f);
        if (nr) {
          for (int i = 0; i < 5; i++) {
            float x = lx(17 + i * 7.6f);
            w.st = st;
            w.bbox({x - .6f, 7, 0}, {x + .6f, H - 4, .5f}, 16);
          }
          w.st = gold();
          w.box({lx(5.9f), 10, .3f}, {1.2f, .8f, .4f});
        }
      }
      {
        vec2 o0{X(48), west ? z0 : z1}, o1{X(48), west ? z1 : z0};
        wall(o0, o1, C, H, f, 9, 0);
      }
      Poly base = rc(std::min(X(0), X(48)), std::max(X(0), X(48)), z0, z1);
      lid(base, H, roofing());
      if (nr) {
        auto bx = [&](float u, float v, float y0, float y1) { k.solidBox({std::min(X(u), X(v)), y0, z0}, {std::max(X(u), X(v)), y1, z1}, SF_CONCRETE); };
        bx(0, 1.2f, 0, H);
        bx(10.6f, 12.2f, 0, H);
        bx(15.4f, 48, 0, H);
        bx(1.2f, 10.6f, 8.6f, H);
        bx(12.2f, 15.4f, 5.6f, H);
        for (float z = z0 + 5; z < z1; z += 7.6f) {
          m.st = lit(0xffd9a0, .4f);
          vec3 q{X(5.9f), 8.86f, z};
          m.box(q, {.5f, .05f, .5f});
        }
      }
      for (float z : {z0, z1}) {
        bool so = z == z1;
        vec2 a{std::min(X(0), X(48)), z}, e{std::max(X(0), X(48)), z};
        if (!so) std::swap(a, e);
        MB w = fr(a, e, 0);
        w.st = st;
        w.bbox({0, 10.6f, 0}, {48, 11.4f, .6f}, 16 | 3);
        w.bbox({-.3f, H - 2.6f, 0}, {48.3f, H - .4f, 1.3f}, 16);
        w.bbox({0, H - .4f, -.3f}, {48, H + 1.2f, .2f}, 16);
        if (nr)
          for (int i = 0; i < 48; i++) w.bbox({i + .25f, H - 3.1f, 0}, {i + .75f, H - 2.6f, .8f}, 16);
      }
      if (west) {
        Poly t = rc(cx - 25, cx + 25, 95, 133);
        prism(t, H, 150, f, 13, H - 11 + 10.2f);
        if (nr) {
          ribs(t, H, 146, 6.4f, 1, .5f, st);
          parapet(t, 150, 1.6f, st);
        }
        cornice(t, 144, 4, 1.6f, st);
        for (vec2 q : t) {
          m.st = st;
          m.bbox({q.x - 2.4f, 138, q.y - 2.4f}, {q.x + 2.4f, 155, q.y + 2.4f}, 4);
          cone(rc(q.x - 2.4f, q.x + 2.4f, q.y - 2.4f, q.y + 2.4f), 155, {q.x, 161, q.y}, verdigris());
        }
        hip(cx - 22, cx + 22, 98, 130, 151, 172, 17, verdigris(.92f), 11.5f);
        if (nr)
          for (int r2 = 0; r2 < 3; r2++)
            for (int i = 0; i < 5 - r2; i++)
              for (float e : {-1.f, 1.f}) {
                float u = (r2 + .45f) / 3.4f, y = 151 + u * 21, z = 114 + e * (16 - 11.5f * u), x = cx + (i - (4 - r2) * .5f) * 7;
                m.st = gold();
                m.bbox({x - .8f, y, z - .9f}, {x + .8f, y + 1.9f, z + .9f});
                m.st = dark();
                m.bbox({x - .5f, y + .3f, z - .95f}, {x + .5f, y + 1.5f, z + .95f});
              }
        Poly l = ngon(cx, 114, 4.4f, 8, PI / 8);
        prism(l, 172, 174, st, 0, -1, false);
        for (int i = 0; i < 8; i++) column({cx + cosf(TAU * i / 8 + .39f) * 3.8f, 174, 114 + sinf(TAU * i / 8 + .39f) * 3.8f}, 6, .42f, gold());
        m.st = lit(0xffc860, .3f);
        m.cyl({cx, 174, 114}, {cx, 180, 114}, 2.2f, 2.2f, nr ? 12 : 6);
        prism(ngon(cx, 114, 4.7f, 8, PI / 8), 180, 181.2f, gold(), 0, -1, false);
        m.st = gold();
        m.ball({cx, 181.2f, 114}, {3.7f, 4.4f, 3.7f}, nr ? 16 : 8, nr ? 9 : 5);
        m.cyl({cx, 185, 114}, {cx, 194, 114}, .5f, .04f, 8);
        for (float e : {-1.f, 1.f}) {
          MB w = e > 0 ? fr({cx - 6, z1}, {cx + 6, z1}, 11) : fr({cx + 6, z0}, {cx - 6, z0}, 11);
          w.st = st;
          w.bbox({0, .6f, 0}, {12, 1.6f, 1.8f}, 16);
          w.st = gold();
          w.cyl({6, 4.6f, 0}, {6, 4.6f, .8f}, 2.6f, 2.6f, nr ? 28 : 10);
          decal(w, {3.7f, 2.3f, .84f}, {4.6f, 0, 0}, {0, 4.6f, 0}, tClock, .06f);
          for (float x : {2.2f, 9.8f}) figure(xform(w.X, {x, 1.6f, 1}), e > 0 ? PI / 2 : -PI / 2, 2.4f, S(0xb8a884, M_STONE, .8f), seated(), true);
        }
        plain(981, 1015, 87.5f, 140.5f, 88, 0xb0a48c, 2, 0xc8bca2, 81, 13);
        plain(1017, 1054, 87.5f, 140.5f, 118, 0x8a5a44, 7, 0xc8bca2, 85, 5, 70, 5);
        plain(1056, 1094, 87.5f, 140.5f, 76, 0xb8aa8c, 1, 0xc8bca2, 89, 5);
      } else {
        plain(1194, 1230, 87.5f, 140.5f, 84, 0xb8aa8c, 1, 0xc8bca2, 91, 5);
        plain(1232, 1268, 87.5f, 140.5f, 132, 0x9a9488, 4, 0xa8a298, 93, 5);
        plain(1270, 1307, 87.5f, 140.5f, 66, 0x7a4636, 7, 0xc8bca2, 97, 7);
      }
    }
    // ---- the steel-crowned tower, 319 m to the tip of its needle ----
    void crown(const Block &b) {
      street(b);
      const float cx = 1363, cz = 340.5f;
      Finish br = face(0xc6c2b8, 1), st = S(0xcac6bc, M_STONE, .7f, 0, .5f), bk = S(0x18191c, M_STONE, .18f, 0, 1), sl = steel();
      Poly a = rc(1333, 1393, 315.5f, 365.5f);
      shopRow(a[1], a[2], C, 5.1f, 0x24262a, 31, 3);
      shopRow(a[2], a[3], C, 5.1f, 0x24262a, 37, 3);
      for (int i : {0, 3}) {
        float L = len(a[(i + 1) & 3] - a[i]), c = L * .5f;
        MB w = fr(a[i], a[(i + 1) & 3], C);
        vec2 p0 = a[i], d = norm(a[(i + 1) & 3] - a[i]);
        shopRow(p0, p0 + d * (c - 6), C, 5.1f, 0x24262a, 41 + i, 1);
        shopRow(p0 + d * (c + 6), a[(i + 1) & 3], C, 5.1f, 0x24262a, 47 + i, 2);
        // black granite portal three storeys tall with a nickel fan over the doors
        w.st = bk;
        w.quad({c - 6, 0, .06f}, {c + 6, 0, .06f}, {c + 6, 14, .06f}, {c - 6, 14, .06f});
        w.bbox({c - 6, 0, -.2f}, {c - 3.6f, 14.6f, .9f}, 16);
        w.bbox({c + 3.6f, 0, -.2f}, {c + 6, 14.6f, .9f}, 16);
        w.bbox({c - 6, 13, -.2f}, {c + 6, 15.4f, 1.0f}, 16);
        decal(w, {c - 3.6f, 3.4f, .1f}, {7.2f, 0, 0}, {0, 9.7f, 0}, tDeco, .04f);
        for (int j = 0; j < 3; j++) decal(w, {c - 3.5f + j * 2.35f, 0, .1f}, {2.3f, 0, 0}, {0, 3.3f, 0}, tEntry, .03f);
        if (nr) {
          w.st = sl;
          w.bbox({c - 3.8f, 3.25f, -.1f}, {c + 3.8f, 3.5f, 1.8f});
          w.st = lit(0xffe2b0, .3f);
          for (int j = 0; j < 5; j++) w.box({c - 3 + j * 1.5f, 3.23f, 1}, {.3f, .02f, .2f});
          w.st = sl;
          for (int j = -3; j <= 3; j++) w.bbox({c + j * 1.0f - .05f, 3.5f, .1f}, {c + j * 1.0f + .05f, 13 - fabsf(j * 1.0f), .3f}, 16);
        }
      }
      std::vector<Tier> t = {{a, 62}, {rc(1338, 1388, 319.5f, 361.5f), 96}, {rc(cx - 16, cx + 16, cz - 16, cz + 16), 205}};
      solidP(a, 0, C + 5.1f);
      tower(t, C + 5.1f, br, st, 5, 6.4f, 1.2f, .45f, 6.8f);
      for (auto &q : t) cornice(q.p, q.y1 - 1.6f, 1.6f, .6f, st, false);
      // brickwork motor-car frieze, its winged caps at the corners, and the eagles further up
      const Poly &s = t[2].p;
      for (int i = 0; i < 4; i++) {
        MB w = fr(s[i], s[(i + 1) & 3], 0);
        decal(w, {.4f, 121, .5f}, {31.2f, 0, 0}, {0, 3, 0}, tFrieze);
        if (nr) {
          w.st = S(0x55585c, M_STONE, .7f);
          for (float y : {120.4f, 124.2f, 196.f, 199.f}) w.bbox({0, y, 0}, {32, y + .5f, .6f}, 16);
        }
      }
      for (int i = 0; i < 4; i++) {
        vec3 c{s[i].x, 0, s[i].y}, d = norm(vec3{s[i].x - cx, 0, s[i].y - cz});
        MB w = k.mb();
        w.X = mAt(c + vec3{0, 126, 0}, atan2f(d.z, d.x));
        w.st = sl;
        if (nr) {
          lathe(w, {.6f, 0, 0}, {0, 1, 0}, {{1.3f, 0}, {1.3f, .4f}, {.7f, 1}, {1.0f, 2.2f}, {.5f, 3}, {.2f, 4.4f}, {0, 4.6f}}, 12);
          for (float e : {-1.f, 1.f})
            for (int j = 0; j < 4; j++)
              w.quad({.4f, 1 + j * .7f, e * .7f}, {-1.4f - j * .5f, 1.6f + j * .9f, e * (2.4f + j * .4f)},
                     {-1.4f - j * .5f, 2.3f + j * .9f, e * (2.4f + j * .4f)}, {.4f, 1.7f + j * .7f, e * .7f});
        }
        w.X = mAt(c + vec3{0, 203.4f, 0}, atan2f(d.z, d.x));
        w.st = sl;
        auto R = [&](float x, float y, float h, float z) { return Ring{{x, y, 0}, {0, h, 0}, {0, 0, z}, sl.col, sl.mat, sl.rough}; };
        Ring g[] = {R(-1, .2f, 1.5f, 1.3f),   R(1.6f, .5f, 1.2f, 1.0f), R(3.0f, 1.0f, .9f, .75f),
                    R(4.0f, 1.2f, .75f, .6f), R(4.8f, .8f, .35f, .25f), R(5.1f, .25f, .08f, .06f)};
        w.loft(g, 6, nr ? 10 : 5);
      }
      // seven nested vaults, each with its fan of triangular windows
      const float W[] = {15.2f, 12.9f, 10.7f, 8.6f, 6.6f, 4.7f, 3.0f}, Y[] = {225, 238, 249.5f, 259.5f, 268, 275.5f, 282};
      float y0 = 205;
      int nt[] = {11, 11, 9, 9, 7, 5, 3};
      for (int i = 0; i < 7; i++) {
        float w = W[i], rise = w * 1.18f, sp = Y[i] - rise;
        int seg = nr ? 20 : 8;
        Poly q = rc(cx - w, cx + w, cz - w, cz + w);
        for (int f = 0; f < 4; f++) {
          MB g = fr(q[f], q[(f + 1) & 3], 0);
          g.st = sl;
          for (int j = 0; j < seg; j++) {
            vec2 u = arcAt((float)j / seg, w, rise, false), v = arcAt((j + 1.f) / seg, w, rise, false);
            g.st = sl;
            g.quad({w + u.x, y0, 0}, {w + v.x, y0, 0}, {w + v.x, sp + v.y, 0}, {w + u.x, sp + u.y, 0});
            auto n = [&](vec2 e) { return norm(vec3{e.x / (w * w), e.y / (rise * rise), 0}); };
            uint32_t id = g.vert({w + u.x, sp + u.y, 0}, n(u), {0, 0});
            g.vert({w + v.x, sp + v.y, 0}, n(v), {1, 0});
            g.vert({w + v.x, sp + v.y, -w}, n(v), {1, w});
            g.vert({w + u.x, sp + u.y, -w}, n(u), {0, w});
            g.tri(id, id + 1, id + 2);
            g.tri(id, id + 2, id + 3);
          }
          int N = nt[i];
          for (int j = 0; j < N; j++) {
            float s1 = (j + .5f) / N;
            vec2 e = arcAt(s1, w, rise, false), t2 = norm(arcAt(s1 + .01f, w, rise, false) - arcAt(s1 - .01f, w, rise, false));
            float hw = w * 1.15f / N, r0 = i == 6 ? .35f : .70f;
            vec3 o{w, sp, .07f}, A = o + vec3{e.x, e.y, 0} * .95f, B = o + vec3{e.x, e.y, 0} * r0;
            vec3 T{t2.x * hw, t2.y * hw, 0};
            g.st = S(rgb(0xfff0cc) * .34f, M_GLOW, .5f, .85f);
            uint32_t id = g.vert(A, {0, 0, 1}, {0, 0});
            g.vert(B - T, {0, 0, 1}, {0, 0});
            g.vert(B + T, {0, 0, 1}, {0, 0});
            g.tri(id, id + 1, id + 2);
            if (nr) {
              g.st = S(0x9aa0a8, M_METAL, .3f, 0, .7f);
              for (float e2 : {-1.f, 1.f}) {
                vec3 p0 = B + T * (e2 * 1.12f), p1 = A, sd = norm(vec3{-(p1.y - p0.y), p1.x - p0.x, 0}) * .16f;
                g.quad(p0 - sd + vec3{0, 0, .1f}, p0 + sd + vec3{0, 0, .1f}, p1 + sd + vec3{0, 0, .1f}, p1 - sd + vec3{0, 0, .1f});
              }
            }
          }
          if (nr) archTrim(g, {w, w - .3f, y0, sp, rise - .3f}, .45f, .3f, sl, false);
        }
        y0 = i < 6 ? Y[i + 1] - W[i + 1] * 1.18f - 6 : 0;
        y0 = std::max(y0, 205.f);
      }
      m.st = sl;
      m.cyl({cx, 279, cz}, {cx, 290, cz}, 2.1f, 1.0f, 8, false);
      m.cyl({cx, 290, cz}, {cx, 319, cz}, 1.0f, .05f, 8, false);
      plain(1395, 1439, 315.5f, 365.5f, 132, 0x9a8a74, 1, 0xc8bca2, 101, 5);
      plain(1441, 1483, 315.5f, 365.5f, 98, 0x7a4636, 7, 0xc8bca2, 103, 7);
    }

    // ---- the silver tower on stilts with its sloping top, a court cut into its corner, the angular church, the market hall ----
    void slant(const Block &b) {
      street(b);
      const float x0 = 1339, x1 = 1387, z0 = -518, z1 = -470, cx = 1363, cz = -494, U = 35, H = 231, T = C + 6 * .17f;
      Finish al = S(0xd0d4d8, M_METAL, .35f, 0, .5f), cw = curtain(0xc8ccd0, 2), gr = S(0xa89a92, M_STONE, .5f, 0, 1);
      Poly p = rc(x0, x1, z0, z1);
      wall(p[0], p[1], U, H, cw, 1);
      wall(p[2], p[3], U, H + 48, cw, 5);
      for (int i : {1, 3}) {
        wall(p[i], p[(i + 1) & 3], U, H, cw, 9 + i);
        float x = p[i].x, s = i == 1 ? 1 : -1;
        m.st = cw;
        uint32_t v = m.vert({x, H, z1}, {s, 0, 0}, {640, H});
        m.vert({x, H, z0}, {s, 0, 0}, {640 + 48, H});
        m.vert({x, H + 48, z0}, {s, 0, 0}, {640 + 48, H + 48});
        m.tri(v, v + 1, v + 2);
      }
      m.st = al;
      m.quad({x0, H, z1}, {x1, H, z1}, {x1, H + 48, z0}, {x0, H + 48, z0});
      if (nr) {
        for (int i = 1; i < 16; i++) {
          float x = x0 + i * 3;
          m.quad({x - .1f, H + .15f, z1}, {x + .1f, H + .15f, z1}, {x + .1f, H + 48.15f, z0}, {x - .1f, H + 48.15f, z0});
        }
        solidP(p, U, H);
        k.solid(SOL_WEDGE, {cx, 0, cz}, {24, 0, 24}, -PI / 2, U, H, H + 48, SF_METAL);
      }
      m.st = S(0x8a8e92, M_METAL, .5f, 0, .3f);
      m.quad({x0, U, z0}, {x1, U, z0}, {x1, U, z1}, {x0, U, z1});
      for (float y : {U, U + 5}) course(p, y - .3f, .9f, .25f, al);
      for (vec2 q : {vec2{cx, z1 + 2.5f}, vec2{cx, z0 - 2.5f}, vec2{x0 + 2.5f, cz}, vec2{x1 - 2.5f, cz}}) {
        bool ns = fabsf(q.x - cx) < 1;
        float zz = ns ? clampf(q.y, z0 + 2.5f, z1 - 2.5f) : q.y;
        box({q.x - (ns ? 3.6f : 2.5f), 0, zz - (ns ? 2.5f : 3.6f)}, {q.x + (ns ? 3.6f : 2.5f), U, zz + (ns ? 2.5f : 3.6f)}, al, SF_METAL, false, 12);
        if (nr)
          for (float y = 6; y < U; y += 3.9f) {
            m.st = S(0x9a9ea2, M_METAL, .4f, 0, .4f);
            m.bbox({q.x - (ns ? 3.64f : 2.54f), y, zz - (ns ? 2.54f : 3.64f)}, {q.x + (ns ? 3.64f : 2.54f), y + .08f, zz + (ns ? 2.54f : 3.64f)}, 12);
          }
      }
      Poly core = cham(cx - 9, cx + 9, cz - 8, cz + 8, 3);
      solidP(core, 0, U);
      for (int i = 0; i < 8; i++)
        if (nr && i % 2 == 0)
          lobby(core[i], core[(i + 1) & 7], T, 6, al, i, false);
        else
          wall(core[i], core[(i + 1) & 7], C, T + 6, S(0x3a3e40, M_METAL, .3f, 0, .5f));
      walls(core, T + 6, U, al);
      if (nr)
        for (float x = x0 + 4; x < x1; x += 8)
          for (float z = z0 + 4; z < z1; z += 8) {
            m.st = lit(0xfff0d8, .35f);
            m.box({x, U - .06f, z}, {1.1f, .05f, .25f});
          }
      // raised terrace round a court at pavement level: steps, hubbas, a cascade and long brick ledges
      auto deck = [&](float a, float c, float d, float e) {
        paving(a, c, d, e, T, S(0xa8786a, M_PAVER, .8f));
        if (nr) k.solidBox({a, 0, d}, {c, T, e}, SF_CONCRETE);
        for (int i = 0; i < 4; i++) {
          Poly q = rc(a, c, d, e);
          wall(q[i], q[(i + 1) & 3], C, T, gr);
        }
      };
      deck(1333, 1393, -520.5f, -489.6f);
      deck(1357.6f, 1393, -489.6f, -467.5f);
      paving(1333, 1357.6f, -489.6f, -467.5f, C + .012f, S(0xa8786a, M_PAVER, .8f));
      stairs({1355.2f, C, -480}, 0, 9, 6, .17f, .40f, gr, 1, 2);
      stairs({1346, C, -487.2f}, -PI / 2, 8, 6, .17f, .40f, gr, 1, 1);
      stairs({1375, C, -466.1f}, -PI / 2, 14, 6, .17f, .34f, gr, 0, 2);
      if (nr) {
        k.rail({{1357.6f, T, -474.8f}, {1357.6f, T, -467.5f}}, SF_CONCRETE, "Court Ledge");
        k.rail({{1333, T, -489.6f}, {1341.4f, T, -489.6f}}, SF_CONCRETE, "Court Ledge");
      }
      ledge({1336, C, -486.6f}, {1340, C + .46f, -485.6f}, "Court Ledge", 0x8a5a4a);
      ledge({1343, C, -471.5f}, {1352, C + .40f, -470.5f}, "Court Ledge", 0x8a5a4a);
      slope({1337.4f, C, -478}, 0, 3, 3.2f, .7f, S(0xb8a89c, M_STONE, .5f, 0, 1));
      slope({1343.4f, C, -478}, PI, 3, 3.2f, .7f, S(0xb8a89c, M_STONE, .5f, 0, 1));
      for (int i = 0; i < 5; i++) {
        float z = -484 - i * .5f;
        m.st = gr;
        box({1350.8f, C, z - .5f}, {1354.6f, C + .24f + i * .22f, z}, gr, SF_CONCRETE, true);
        m.st = S(0x2a6a70, M_WATER, .05f, 0, .3f);
        m.quad({1351, C + .25f + i * .22f, z - .02f}, {1354.4f, C + .25f + i * .22f, z - .02f}, {1354.4f, C + .25f + i * .22f, z - .48f},
               {1351, C + .25f + i * .22f, z - .48f});
      }
      if (nr) {
        for (int i = 0; i < 4; i++) umbrella({1376 + i * 4.2f, T, -486.5f - 3 * (i & 1)}, i & 1 ? 0xe8e4d8 : 0x7a1420);
        for (float x : {1360.f, 1390.f}) lantern({x, T, -468.6f});
      }
      // the church: a granite rock split by a tall window
      {
        vec2 q[4] = {{1335, -502}, {1354, -502}, {1354, -519}, {1335, -519}};
        float h[4] = {13, 20, 27, 18};
        Finish f = S(0x8d8680, M_STONE, .8f, 0, 1);
        for (int i = 0; i < 4; i++) {
          vec2 a = q[i], c = q[(i + 1) & 3];
          m.st = f;
          m.quad({a.x, C, a.y}, {c.x, C, c.y}, {c.x, h[(i + 1) & 3], c.y}, {a.x, h[i], a.y});
        }
        m.st = S(0x77706a, M_STONE, .8f, 0, 1);
        m.quad({q[0].x, h[0], q[0].y}, {q[1].x, h[1], q[1].y}, {q[2].x, h[2], q[2].y}, {q[3].x, h[3], q[3].y});
        solidP(rc(1335, 1354, -519, -502), 0, 17);
        for (int i : {0, 3}) {
          MB w = fr(q[i], q[(i + 1) & 3], T);
          float L = len(q[(i + 1) & 3] - q[i]);
          w.st = curtain(0x3a4a50, 1);
          w.quadUV({L * .5f - .8f, 0, .05f}, {L * .5f + .8f, 0, .05f}, {L * .5f + .8f, 13.4f, .05f}, {L * .5f - .8f, 12.6f, .05f}, {0, 0, 1.6f, 13});
          w.st = al;
          if (nr)
            for (float e : {-.95f, .85f}) w.bbox({L * .5f + e, 0, 0}, {L * .5f + e + .1f, 13, .3f}, 16);
          decal(w, {L * .5f + 1.6f, .05f, .05f}, {2, 0, 0}, {0, 2.8f, 0}, tEntry);
        }
        if (nr) {
          m.st = steel();
          m.box({1337, 22, -516}, {.09f, 5, .09f});
          m.box({1337, 25, -516}, {.09f, .09f, 1.1f});
        }
      }
      // the market hall steps back like a staircase
      {
        Poly a = rc(1395, 1483, -520.5f, -467.5f);
        shopRow(a[0], a[1], C, 5.1f, 0x9aa0a4, 51, 2);
        shopRow(a[1], a[2], C, 5.1f, 0x9aa0a4, 57, 3);
        shopRow(a[2], a[3], C, 5.1f, 0x9aa0a4, 61, 1);
        wall(a[3], a[0], C, C + 5.1f, al);
        solidP(a, 0, C + 5.1f);
        tower({{a, 14}, {rc(1400, 1483, -515.5f, -472.5f), 20}, {rc(1405, 1483, -510.5f, -477.5f), 26}, {rc(1410, 1483, -505, -483), 32}}, C + 5.1f, cw, al,
              23);
        MB w = fr(a[0], a[1], 0);
        decal(w, {30, 6.2f, .3f}, {20, 0, 0}, {0, 3.5f, 0}, tMarket, .1f);
        MB e = fr(a[3], a[0], 0);
        decal(e, {14, 6.4f, .3f}, {24, 0, 0}, {0, 3.8f, 0}, tCiti, .1f);
        plant(1420, 1475, -503, -486, 32, 12);
      }
    }

    // ---- two slabs across Park Avenue: green glass over an open courtyard, and bronze behind a fountain plaza ----
    void lever(const Block &b) {
      street(b);
      if (b.n == 53) {
        const float x0 = 1160, x1 = 1216, z0 = -520.5f, z1 = -467.5f, cx0 = 1171, cx1 = 1203, cz0 = -499, cz1 = -478;
        Finish st = steel(), gl = curtain(0x2f6a5c, 4);
        Poly o = rc(x0, x1, z0, z1), in = rc(cx0, cx1, cz0, cz1);
        walls(o, 4.2f, 9.2f, gl, 3, 0);
        for (int i = 0; i < 4; i++) wall(in[(i + 1) & 3], in[i], 4.2f, 9.2f, gl, 7 + i, 0);
        course(o, 4, .5f, .2f, st);
        course(o, 9, .7f, .2f, st);
        auto ring = [&](float y, Finish f) {
          paving(x0, x1, z0, cz0, y, f);
          paving(x0, x1, cz1, z1, y, f);
          paving(x0, cx0, cz0, cz1, y, f);
          paving(cx1, x1, cz0, cz1, y, f);
        };
        ring(4.2f, S(0xe8e4d8, M_PLAIN, .8f, .03f));
        ring(9.2f, S(0x6a7a4a, M_ROOF, .95f));
        if (nr) {
          for (vec4 q : {vec4{x0, x1, z0, cz0}, vec4{x0, x1, cz1, z1}, vec4{x0, cx0, cz0, cz1}, vec4{cx1, x1, cz0, cz1}})
            k.solidBox({q.x, 4.2f, q.z}, {q.y, 9.2f, q.w}, SF_CONCRETE);
          for (float x = x0 + 1; x < x1; x += 6.75f)
            for (float z = z0 + 1; z < z1; z += 6.4f) {
              if (x > cx0 && x < cx1 && z > cz0 && z < cz1) continue;
              if (x > 1181 && z < -500) continue;
              cyl({x, C, z}, 4.1f, .3f, .3f, 12, st, SF_METAL, false);
              if (x + 3 > cx0 && x + 3 < cx1 && z + 3 > cz0 && z + 3 < cz1) continue;
              m.st = lit(0xfff0d8, .3f);
              m.cyl({x + 3, 4.12f, z + 3}, {x + 3, 4.19f, z + 3}, .22f, .22f, 8);
            }
        }
        paving(x0, x1, z0, z1, C + .012f, S(0xc8c4b8, M_STONE, .5f, 0, 1));
        Poly lo = rc(1182, 1215, -519, -501.5f);
        for (int i = 0; i < 4; i++) lobby(lo[i], lo[(i + 1) & 3], C, 4.05f, st, i, false);
        solidP(lo, 0, 4.2f);
        Poly s = rc(1163, 1216, -519, -501.5f);
        tower({{s, 96}}, 9.2f, gl, S(0x3a5a50, M_METAL, .3f, 0, .6f), 11, 0);
        if (nr) {
          ribs(s, 9.2f, 92, 3.2f, .12f, .16f, st);
        }
        plant(1175, 1205, -516, -504, 96, 5);
        {
          MB w = fr(o[3], o[0], 0);
          decal(w, {17, 6.0f, .25f}, {14, 0, 0}, {0, 2.4f, 0}, tLyra, .1f);
        }
        bed({1176, C, -494}, {1189, C + .55f, -490.4f}, "Lyra Planter", 31, .5f, .5f, 0xb8b4ac);
        ledge({1176, C, -486}, {1186, C + .42f, -484.8f}, "Lyra Ledge", 0x2a2c30);
        ledge({1191, C, -486}, {1199, C + .55f, -484.8f}, "Lyra Ledge", 0x2a2c30);
        shrub({1182.5f, C + .5f, -492.2f}, 7.5f, 0xd8a02a, 5, 220);
        shrub({1196, C, -492}, 6, 0xc8552a, 6, 160);
        if (nr)
          for (float z : {-494.f, -491.f}) bench_(1200, z, PI / 2);
        {
          m.st = S(0xe8e6e0, M_STONE, .3f, 0, 0);
          hoop({1165.6f, C + 2, -472}, {1, 0, 0}, {0, 1, 0}, 1.4f, .5f, 26);
          box({1164.6f, C, -473}, {1166.6f, C + .3f, -471}, granite());
        }
        plain(1218, 1262, z0, z1, 110, 0x8a8a84, 4, 0xa8a298, 111, 5);
        plain(1264, 1307, z0, z1, 78, 0xb8aa8c, 1, 0xc8bca2, 113, 7);
      } else {
        const float T = C + .51f, x0 = 1190, x1 = 1216, z0 = -440, z1 = -396, H = 157;
        Finish br = S(0x4a3826, M_METAL, .35f, 0, .5f), pk = S(0xb8a8a0, M_STONE, .5f, 0, 1);
        Poly s = rc(x0, x1, z0, z1);
        lobby(s[3], s[0], T, 8, br, 3, false);
        lobby(s[0], s[1], T, 8, br, 4, false);
        lobby(s[2], s[3], T, 8, br, 5, false);
        wall(s[1], s[2], C, T + 8, br);
        solidP(s, 0, T + 8);
        prism(s, T + 8, H, curtain(0x4a3420, 1), 3);
        course(s, T + 7.6f, .8f, .25f, br);
        course(s, H - 7, 7.4f, .15f, br);
        if (nr) {
          ribs(s, T + 8, H - 6, 1.6f, .10f, .28f, br);
          for (int i : {0, 2, 3}) {
            float L = len(s[(i + 1) & 3] - s[i]);
            MB w = fr(s[i], s[(i + 1) & 3], T);
            w.st = br;
            int n = (int)(L / 8.6f);
            for (int j = 0; j <= n; j++) w.bbox({clampf(L * j / n, .5f, L - .5f) - .5f, 0, .05f}, {clampf(L * j / n, .5f, L - .5f) + .5f, 8, .7f}, 16);
          }
        }
        plant(x0 + 3, x1 - 3, z0 + 5, z1 - 5, H, 9);
        // pink granite plaza: three shallow steps, two pools with jets, long dark marble benches down the sides
        paving(1161.3f, x0, -443.5f, -392.5f, T, pk);
        if (nr) k.solidBox({1161.3f, 0, -443.5f}, {x0, T, -392.5f}, SF_CONCRETE);
        paving(x0, x1, z1, -392.5f, T, pk);
        paving(x0, x1, -443.5f, z0, T, pk);
        if (nr) {
          k.solidBox({x0, 0, z1}, {x1, T, -392.5f}, SF_CONCRETE);
          k.solidBox({x0, 0, -443.5f}, {x1, T, z0}, SF_CONCRETE);
        }
        walls(rc(1161.3f, x1, -443.5f, -392.5f), C, T, S(0x9a8a84, M_STONE, .6f, 0, 1));
        stairs({1160.2f, C, -418}, 0, 27, 3, .17f, .38f, pk, 0, 0);
        for (float e : {-1.f, 1.f}) {
          float a = e < 0 ? -440.5f : -405, c = a + 9.5f;
          pool({1166, T, a}, {1184, T + .30f, c}, "Plaza Pool", 0x6a625c, .6f);
          if (nr)
            for (int i = 0; i < 6; i++) jet({1171 + (i % 3) * 4.f, T + .22f, a + 3 + (i / 3) * 3.5f});
          box({1161.3f, T, e < 0 ? -443.5f : -393.5f}, {1188, T + .55f, e < 0 ? -442.5f : -392.5f}, S(0x2c4438, M_STONE, .2f, 0, 1), SF_CONCRETE, true, 4);
          if (nr)
            for (float z : {e < 0 ? -443.5f : -393.5f, e < 0 ? -442.5f : -392.5f})
              k.rail({{1161.3f, T + .55f, z}, {1188, T + .55f, z}}, SF_CONCRETE, "Green Marble");
          for (int i = 0; i < 3; i++) shrub({1192 + i * 8.f, T, e < 0 ? -441.8f : -394.2f}, 5.5f, i & 1 ? 0xd8a02a : 0xb8b43a, i + 60, 130);
        }
        if (nr) {
          ledge({1174, T, -423}, {1182, T + .45f, -422}, "Plaza Bench", 0x2c4438);
          ledge({1174, T, -414}, {1182, T + .45f, -413}, "Plaza Bench", 0x2c4438);
          flag({1163, T, -431.5f}, 10, tFlags[0], .4f);
          flag({1163, T, -404.5f}, 10, tFlags[5], .4f);
        }
        plain(1220, 1263, -444.5f, -391.5f, 88, 0x9a9488, 4, 0xa8a298, 121, 5);
        plain(1265, 1307, -444.5f, -391.5f, 124, 0x7a4a3a, 7, 0xc8bca2, 123, 7);
      }
    }

    // ---- the chateau hotel on its fountain square ----
    void hotel(const Block &b) {
      street(b);
      const float x0 = 690, x1 = 738, z0 = -897.5f, z1 = -847.5f, H = 61.2f;
      Finish wh = face(0xd2cab6, 1), st = S(0xc8c0aa, M_STONE, .75f, 0, .8f), gr = verdigris(.95f);
      Poly p = rc(x0, x1, z0, z1);
      solidP(p, 0, H);
      walls(p, 11.9f, H, wh, 3, 10.2f);
      for (int i = 0; i < 4; i++) {
        MB w = fr(p[i], p[(i + 1) & 3], C);
        float L = len(p[(i + 1) & 3] - p[i]);
        int n = 8;
        for (int j = 0; j < n; j++) {
          float a = L * j / n, c = L * (j + 1) / n, mid = (a + c) * .5f;
          bool door = (i == 1 && (j == 3 || j == 4));
          if (!nr) {
            w.st = st;
            if (!j) w.quad({0, 0, 0}, {L, 0, 0}, {L, 11.8f, 0}, {0, 11.8f, 0});
            w.st = curtain(0x4a4030, 1);
            w.quad({mid - 1.7f, door ? 0 : 1.1f, .04f}, {mid + 1.7f, door ? 0 : 1.1f, .04f}, {mid + 1.7f, 5.8f, .04f}, {mid - 1.7f, 5.8f, .04f});
            continue;
          }
          Arch g{mid, 1.8f, door ? 0 : 1.1f, 4.4f, 1.8f};
          arched(w, a, c, 0, 7.4f, g, .7f, st, st);
          if (door)
            pane(w, g, -.7f, S({1, 1, 1}, M_SIGN, .5f, .02f), &tEntry);
          else
            pane(w, g, -.7f, curtain(0x4a4030, 1), nullptr, j * 20.f);
          archTrim(w, g, .35f, .2f, st);
          if (nr) {
            w.st = st;
            for (int q = 0; q < 5; q++) w.bbox({a, .9f + q * 1.3f, 0}, {a + 1.0f, 1.9f + q * 1.3f, .12f}, 16);
          }
          w.st = st;
          w.quad({a, 7.4f, 0}, {c, 7.4f, 0}, {c, 11.8f, 0}, {a, 11.8f, 0});
          w.st = curtain(0x4a4030, 1);
          w.quadUV({mid - 1.3f, 8.1f, .05f}, {mid + 1.3f, 8.1f, .05f}, {mid + 1.3f, 10.9f, .05f}, {mid - 1.3f, 10.9f, .05f},
                   {j * 9.f, 0, j * 9.f + 3.2f, 3.9f});
          if (nr) {
            w.st = st;
            w.bbox({mid - 1.7f, 7.5f, 0}, {mid + 1.7f, 7.8f, .7f}, 16);
            w.st = iron();
            for (int q = 0; q < 9; q++) w.box({mid - 1.6f + q * .4f, 8.2f, .62f}, {.02f, .4f, .02f});
            w.bbox({mid - 1.7f, 8.56f, .58f}, {mid + 1.7f, 8.62f, .66f});
          }
        }
      }
      cornice(p, 7.4f, .7f, .5f, st, false);
      cornice(p, 11.2f, 1.1f, .8f, st);
      course(p, 46, .7f, .4f, st);
      cornice(p, H - 2, 2.2f, 1.5f, st);
      // chateau roof: steep copper slopes, gables, dormers in two rows, chimneys, corner turrets under pointed caps
      hip(x0 + .5f, x1 - .5f, z0 + .5f, z1 - .5f, H, H + 15, 7, gr);
      if (nr) {
        m.st = S(0x5a8a78, M_METAL, .6f, 0, .2f);
        for (float x = x0 + 8; x < x1 - 7.5f; x += 1.1f)
          for (float z : {z0 + 7.5f, z1 - 7.5f}) m.box({x, H + 15.4f, z}, {.05f, .45f, .05f});
      }
      for (int i = 0; i < 4; i++) {
        MB w = fr(p[i], p[(i + 1) & 3], H);
        float L = len(p[(i + 1) & 3] - p[i]);
        gable(w, L * .5f - 8, L * .5f + 8, 0, 14, -.2f, st);
        w.st = curtain(0x4a4030, 1);
        w.quadUV({L * .5f - 3, 1, -.1f}, {L * .5f + 3, 1, -.1f}, {L * .5f + 3, 5.6f, -.1f}, {L * .5f - 3, 5.6f, -.1f}, {0, 0, 6.4f, 7.8f});
        w.st = gr;
        w.quad({L * .5f - 8, 0, -.2f}, {L * .5f, 14, -.2f}, {L * .5f, 14, -7}, {L * .5f - 8, 0, -7});
        w.quad({L * .5f, 14, -.2f}, {L * .5f + 8, 0, -.2f}, {L * .5f + 8, 0, -7}, {L * .5f, 14, -7});
        if (nr)
          for (int r2 = 0; r2 < 2; r2++)
            for (int j = 0; j < 8; j++) {
              float x = lerp(6.f, L - 6, j / 7.f);
              if (fabsf(x - L * .5f) < 9.2f - r2 * 3) continue;
              float y = 1.2f + r2 * 6, zz = -.5f - y * .467f;
              w.st = st;
              w.bbox({x - .9f, y, zz - 1.4f}, {x + .9f, y + 2.6f, zz + .5f}, 16);
              w.st = dark();
              w.quad({x - .55f, y + .4f, zz + .53f}, {x + .55f, y + .4f, zz + .53f}, {x + .55f, y + 2.2f, zz + .53f}, {x - .55f, y + 2.2f, zz + .53f});
              gable(w, x - 1.1f, x + 1.1f, y + 2.6f, 1.3f, zz + .55f, gr, false);
              w.st = gr;
              w.quad({x - 1.1f, y + 2.6f, zz + .55f}, {x, y + 3.9f, zz + .55f}, {x, y + 3.9f, zz - 2}, {x - 1.1f, y + 2.6f, zz - 2});
              w.quad({x, y + 3.9f, zz + .55f}, {x + 1.1f, y + 2.6f, zz + .55f}, {x + 1.1f, y + 2.6f, zz - 2}, {x, y + 3.9f, zz - 2});
            }
      }
      for (vec2 q : {vec2{x1 - 1.5f, z0 + 1.5f}, vec2{x1 - 1.5f, z1 - 1.5f}, vec2{x0 + 1.5f, z0 + 1.5f}, vec2{x0 + 1.5f, z1 - 1.5f}}) {
        Poly t = ngon(q.x, q.y, 4.6f, nr ? 14 : 8);
        walls(t, 11.9f, H + 5, wh, 3, 10.2f);
        m.st = st;
        m.cyl({q.x, 8, q.y}, {q.x, 11.9f, q.y}, 1.6f, 4.6f, nr ? 14 : 8);
        cornice(t, H + 3.6f, 1.6f, .7f, st, false);
        cone(ngon(q.x, q.y, 5.1f, nr ? 14 : 8), H + 5, {q.x, H + 19, q.y}, gr);
        m.st = gold();
        m.box({q.x, H + 19.8f, q.y}, {.1f, 1, .1f});
      }
      for (vec2 q : {vec2{702, -886}, vec2{726, -886}, vec2{702, -859}, vec2{726, -859}})
        box({q.x - 1, H + 8, q.y - 1.8f}, {q.x + 1, H + 19, q.y + 1.8f}, S(0xa87a5a, M_BRICK, .9f));
      {
        MB w = fr(p[1], p[2], C);
        w.st = S(0x7a1420, M_CLOTH, .85f);
        w.quad({19, 5.2f, 0}, {31, 5.2f, 0}, {31, 4.2f, 4.2f}, {19, 4.2f, 4.2f});
        decal(w, {19, 3.2f, 4.22f}, {12, 0, 0}, {0, 1.0f, 0}, tAwn, .05f);
        if (nr) {
          w.st = gold();
          for (float x : {19.2f, 25.f, 30.8f}) w.cyl({x, 0, 4.1f}, {x, 3.3f, 4.1f}, .06f, .06f, 8, false);
          w.st = S(0x8a1420, M_CLOTH, .9f);
          w.quad({22.6f, .02f, .1f}, {22.6f, .02f, 4.4f}, {27.4f, .02f, 4.4f}, {27.4f, .02f, .1f});
        }
        decal(w, {16, 12.6f, .3f}, {18, 0, 0}, {0, 2.5f, 0}, tHotel, .08f);
        if (nr)
          for (int i = 0; i < 4; i++) {
            vec3 q = xform(w.X, {13 + i * 8.f, 12.4f, .4f});
            flag(q, 5, tFlags[i * 3], .15f, 2.4f);
          }
      }
      // fountain square: five bowls stepping down from a bronze girl with a basket
      const vec3 f{760.5f, C, -872};
      Finish pv = S(0xb0a89c, M_STONE, .6f, 0, 1);
      paving(743, 779, z0, z1, C + .012f, pv);
      m.st = pv;
      auto bowl = [&](float y, float r, float h, float foot) {
        m.st = S(0xb8ae98, M_STONE, .7f, 0, .7f);
        lathe(m, f, {0, 1, 0},
              {{foot, y},
               {foot * 1.05f, y + h * .4f},
               {r * .7f, y + h * .75f},
               {r, y + h * .9f},
               {r, y + h * .9f},
               {r, y + h},
               {r, y + h},
               {r - .28f, y + h},
               {r - .28f, y + h},
               {r - .3f, y + h - .16f}},
              nr ? 40 : 14);
        m.st = S(0x2a6a70, M_WATER, .05f, 0, .3f);
        m.cyl(f + vec3{0, y + h - .14f, 0}, f + vec3{0, y + h - .12f, 0}, r - .29f, r - .29f, nr ? 40 : 14);
        if (nr) {
          m.st = S(0xbfd8e0, M_WATER, .05f, .02f, .2f);
          for (int i = 0; i < 26; i++) {
            float a = TAU * i / 26;
            vec3 q = f + vec3{cosf(a) * (r - .02f), y + h - .04f, sinf(a) * (r - .02f)}, o{cosf(a) * .12f, 0, sinf(a) * .12f};
            m.cyl(q, q + o * 1.6f + vec3{0, -h - .25f, 0}, .012f, .025f, 4, false);
          }
        }
      };
      bowl(0, 8.2f, .55f, 7.9f);
      bowl(.5f, 5.6f, .8f, 3.6f);
      bowl(1.3f, 3.9f, .9f, 2.0f);
      bowl(2.2f, 2.6f, .9f, 1.2f);
      bowl(3.1f, 1.6f, .8f, .7f);
      if (nr) {
        k.solid(SOL_CYL, f, {8.2f, 0, 8.2f}, 0, 0, C + .55f, C + .55f, SF_CONCRETE, true);
        k.solid(SOL_CYL, f, {5.6f, 0, 5.6f}, 0, 0, C + 1.3f, C + 1.3f, SF_CONCRETE);
        k.solid(SOL_CYL, f, {2.6f, 0, 2.6f}, 0, 0, C + 4, C + 4, SF_CONCRETE);
        std::vector<vec3> r;
        for (int i = 0; i <= 28; i++) {
          float a = TAU * i / 28;
          r.push_back(f + vec3{cosf(a) * 8.15f, .56f, sinf(a) * 8.15f});
        }
        k.rail(r, SF_CONCRETE, "Fountain Rim");
        for (int i = 0; i < 4; i++) {
          float a = TAU * i / 4 + .7f;
          jet(f + vec3{cosf(a) * 4.6f, 1.2f, sinf(a) * 4.6f});
        }
        jet(f + vec3{0, 3.9f, 0});
      }
      cyl(f + vec3{0, 3.8f, 0}, .5f, .6f, .5f, 12, bronze());
      figure(f + vec3{0, 4.3f, 0}, 0, 1.25f, bronze(),
             {{0, .95f, 0},
              {.05f, 1.33f, .02f},
              {.12f, 1.63f, .06f},
              {.46f, 1.02f, -.20f},
              {.18f, 1.08f, -.34f},
              {.46f, 1.02f, .20f},
              {.18f, 1.10f, .34f},
              {.08f, .52f, -.10f},
              {0, .05f, -.12f},
              {.14f, .56f, .12f},
              {-.12f, .14f, .14f}},
             true);
      m.st = bronze();
      m.cyl(f + vec3{.58f, 5.48f, 0}, f + vec3{.58f, 5.76f, 0}, .2f, .34f, 10);
      for (float e : {-1.f, 1.f}) stairs({760.5f, C, -872 + e * 12.2f}, -e * PI / 2, 14, 3, .15f, .45f, pv, 0, 0);
      for (float e : {-1.f, 1.f}) {
        bed({745, C, -872 + e * 20 - 1.4f}, {755, C + .5f, -872 + e * 20 + 1.4f}, "Square Planter", 7 + (int)e, .6f, .4f);
        bed({766, C, -872 + e * 20 - 1.4f}, {776, C + .5f, -872 + e * 20 + 1.4f}, "Square Planter", 9 + (int)e, .6f, .4f);
        shrub({750, C + .4f, -872 + e * 20}, 6, 0xd8a02a, 71, 150);
        shrub({771, C + .4f, -872 + e * 20}, 6, 0xc8b43a, 72, 150);
        for (float x : {746.f, 760.5f, 775.f}) lantern({x, C, -872 + e * 15.4f});
        if (nr)
          for (float x : {749.f, 772.f}) bench_(x, -872 + e * 15.4f, e > 0 ? PI : 0);
      }
      if (nr)
        for (int i = 0; i < 3; i++) carriage({700 + i * 11.f, 0, -904.2f}, PI, i);
      plain(629, 657, z0, z1, 112, 0xb8a888, 1, 0xc8bca2, 131, 13);
      plain(659, 688, z0, z1, 84, 0xa89880, 2, 0xc8bca2, 133, 5);
    }
    // Horse and open carriage waiting for a fare.
    void carriage(vec3 p, float yaw, int seed) {
      static const unsigned hc[] = {0x4a3020, 0xb8b0a4, 0x241a14}, cc[] = {0xf0ece0, 0x6a1420, 0x1a3a2a};
      horse(p + yawDir(yaw) * 2.4f, yaw, 1.05f, S(hc[seed % 3], M_PLAIN, .7f));
      MB w = k.mb();
      w.X = mAt(p, yaw);
      w.st = S(cc[seed % 3], M_CARPAINT, .35f);
      w.bbox({-2.0f, .62f, -.62f}, {-.2f, .72f, .62f});
      for (float z : {-.62f, .58f}) w.bbox({-1.9f, .72f, z}, {-.3f, 1.12f, z + .04f});
      w.bbox({-2.0f, .72f, -.62f}, {-1.9f, 1.55f, .62f});
      w.st = S(0x7a1420, M_CLOTH, .8f);
      w.bbox({-1.9f, .95f, -.55f}, {-1.35f, 1.1f, .55f});
      w.bbox({.1f, 1.25f, -.5f}, {.5f, 1.38f, .5f});
      w.st = dark();
      w.bbox({0, .7f, -.4f}, {.5f, 1.25f, .4f});
      patch(w, nr ? 8 : 2, 1, [](float u, float v) {
        float a = PI * .5f + u * 1.9f;
        return vec3{-1.55f + cosf(a) * .85f, 1.15f + sinf(a) * .85f, lerp(-.62f, .62f, v)};
      });
      for (float z : {-.62f, .62f})
        patch(w, nr ? 8 : 2, 1, [z](float u, float v) {
          float a = PI * .5f + u * 1.9f;
          return vec3{-1.55f + cosf(a) * .85f * v, 1.15f + sinf(a) * .85f * v, z};
        });
      for (float x : {-1.55f, .15f})
        for (float z : {-.78f, .78f}) {
          float r = x < 0 ? .58f : .42f;
          w.st = S(0xc8a050, M_PLAIN, .6f);
          int n = nr ? 20 : 8;
          for (int i = 0; i < n; i++) {
            float a = TAU * i / n, c = TAU * (i + 1) / n;
            w.quad({x + cosf(a) * r, r + sinf(a) * r, z}, {x + cosf(c) * r, r + sinf(c) * r, z}, {x + cosf(c) * r * .88f, r + sinf(c) * r * .88f, z},
                   {x + cosf(a) * r * .88f, r + sinf(a) * r * .88f, z});
          }
          if (nr)
            for (int i = 0; i < 6; i++) {
              float a = PI * i / 6;
              w.cyl({x - cosf(a) * r * .9f, r - sinf(a) * r * .9f, z}, {x + cosf(a) * r * .9f, r + sinf(a) * r * .9f, z}, .016f, .016f, 4, false);
            }
        }
      w.st = dark();
      for (float z : {-.42f, .42f}) w.cyl({.4f, .75f, z}, {2.9f, 1.15f, z}, .03f, .03f, 5, false);
      if (nr) {
        vec3 c = p + yawDir(yaw) * .8f;
        k.solid(SOL_BOX, c, {2.9f, 0, .7f}, yaw, 0, 1.5f, 1.5f, SF_WOOD);
      }
    }

    // ---- the concert hall, the needle beside it, the tea room and the black wedge ----
    void hall(const Block &b) {
      street(b);
      const float x0 = 453, x1 = 500, z0 = -745.5f, z1 = -695.5f;
      Finish tc = S(0x9a6a4a, M_STONE, .8f, 0, .6f), dk = S(0x7d5238, M_STONE, .8f, 0, .8f), wn = curtain(0x4a3a28, 1);
      Poly p = rc(x0, x1, z0, z1);
      solidP(p, 0, 27);
      for (int i = 0; i < 4; i++) {
        MB w = fr(p[i], p[(i + 1) & 3], C);
        float L = len(p[(i + 1) & 3] - p[i]);
        int n = i == 2 ? 7 : 8;
        bool front = i == 2;
        if (i == 1) {
          w.st = S(0x7a4a34, M_BRICK, .9f);
          w.quad({0, 0, 0}, {L, 0, 0}, {L, 27, 0}, {0, 27, 0});
          continue;
        }
        for (int j = 0; j < n; j++) {
          float a = L * j / n, c = L * (j + 1) / n, mid = (a + c) * .5f;
          bool door = front && j > 0 && j < n - 1;
          if (!nr) {
            w.st = tc;
            if (!j) w.quad({0, 0, 0}, {L, 0, 0}, {L, 27, 0}, {0, 27, 0});
            w.st = wn;
            for (vec2 y : {vec2{door ? 0 : 1.2f, 5.7f}, vec2{10, 16.3f}, vec2{20.4f, 23.6f}})
              w.quad({mid - 1.8f, y.x, .05f}, {mid + 1.8f, y.x, .05f}, {mid + 1.8f, y.y, .05f}, {mid - 1.8f, y.y, .05f});
            continue;
          }
          Arch g{mid, 2, door ? 0 : 1.2f, 4.2f, 2};
          arched(w, a, c, 0, 8, g, 1, dk, dk);
          if (door)
            pane(w, g, -1, S({1, 1, 1}, M_SIGN, .5f, .04f), &tEntry);
          else
            pane(w, g, -1, wn, nullptr, j * 20.f);
          archTrim(w, g, .4f, .25f, tc);
          Arch u{mid, 1.7f, 10, 15, 1.7f};
          arched(w, a, c, 9, 19, u, .7f, tc, dk);
          pane(w, u, -.7f, wn, nullptr, j * 20.f);
          archTrim(w, u, .35f, .3f, S(0xac7c5c, M_STONE, .8f));
          w.st = tc;
          w.quad({a, 8, 0}, {c, 8, 0}, {c, 9, 0}, {a, 9, 0});
          w.quad({a, 19, 0}, {c, 19, 0}, {c, 27, 0}, {a, 27, 0});
          w.st = wn;
          w.quadUV({mid - 1.6f, 20.4f, .05f}, {mid + 1.6f, 20.4f, .05f}, {mid + 1.6f, 23.6f, .05f}, {mid - 1.6f, 23.6f, .05f},
                   {j * 7.f, 0, j * 7.f + 3.2f, 3.9f});
          if (nr) {
            w.st = tc;
            w.bbox({a - .35f, 9, 0}, {a + .35f, 25, .4f}, 16);
            if (!door || j % 2) decal(w, {c - 1.0f, 1.4f, .12f}, {1.7f, 0, 0}, {0, 1.8f, 0}, tPost[(i + j) % 3], .03f);
          }
        }
        if (front) {
          decal(w, {L * .5f - 9, 8.05f, .7f}, {18, 0, 0}, {0, 2.5f, 0}, tConcert, .06f);
          if (nr) {
            w.st = bronze();
            w.bbox({L * .5f - 13, 6.9f, 0}, {L * .5f + 13, 7.3f, 3.6f});
            w.st = lit(0xffdca0, .3f);
            for (int j = 0; j < 13; j++) w.box({L * .5f - 12 + j * 2, 6.88f, 2}, {.2f, .03f, .2f});
            for (int j = 0; j < 3; j++) flag(xform(w.X, {L * .5f - 6 + j * 6, 11, .6f}), 4.5f, tFlags[j * 4], PI / 2, 2.2f);
          }
        }
      }
      cornice(p, 8.2f, 1, .6f, tc);
      cornice(p, 18.6f, .9f, .5f, tc);
      cornice(p, 25.6f, 2, 1.3f, tc);
      lid(p, 27, roofing());
      parapet(p, 27, 1.2f, tc);
      prism(rc(x0 + 4, x1 - 8, z0 + 16, z1 - 4), 27, 47, S(0x8a5a40, M_BRICK, .9f), 3);
      hip(x0 + 2, x1 - 2, z0 + 2, z0 + 15, 27, 33, 5, S(0x5a4a42, M_ROOF));
      if (nr) k.waterTower({x0 + 12, 47, z1 - 14}, 1);
      // the needle: sixty storeys, five windows wide, belts of green and ochre
      {
        Poly q = rc(502, 519.5f, z0, -713);
        shopRow(q[2], q[3], C, 5.1f, 0x8a5230, 71);
        for (int i : {0, 1, 3}) wall(q[i], q[(i + 1) & 3], C, C + 5.1f, S(0x9a5a36, M_BRICK, .9f));
        solidP(q, 0, 6);
        tower({{q, 150}, {rc(502, 519.5f, z0 + 4, -716), 231}}, C + 5.1f, face(0x8f6446, 7), S(0x6a3a22, M_STONE, .8f), 13, 0, 0, 0, 6.8f);
        for (int i = 1; i < 14; i++)
          course(i < 9 ? q : rc(502, 519.5f, z0 + 4, -716), 5 + i * 16.4f, .8f, .18f, S(i & 1 ? 0x3a5a48 : 0xc89a4a, M_STONE, .7f, 0, 1));
        Poly o = rc(502, 519.5f, z0 + 4, -716);
        for (int i : {0, 2}) {
          MB w = fr(o[i], o[(i + 1) & 3], 231);
          w.st = iron();
          w.bbox({-.4f, 0, 0}, {17.9f, 3.4f, 1.6f}, 16);
        }
      }
      {
        Poly q = rc(521.5f, 529.5f, z0, -713);
        solidP(q, 0, 15);
        walls(q, C, 15, S(0x9a3a2a, M_BRICK, .9f));
        lid(q, 15, roofing());
        cornice(q, 14, 1, .5f, gold());
        MB w = fr(q[2], q[3], C);
        w.st = S(0x7a1420, M_CLOTH, .8f);
        w.quad({.6f, 3.9f, 0}, {7.4f, 3.9f, 0}, {7.4f, 3.1f, 2.4f}, {.6f, 3.1f, 2.4f});
        decal(w, {.4f, 4.2f, .15f}, {7.2f, 0, 0}, {0, 1.16f, 0}, tVaria, .12f);
        decal(w, {3, 0, .06f}, {2, 0, 0}, {0, 2.9f, 0}, tEntry, .04f);
        w.st = S({1, 1, 1}, M_WINDOW, .3f);
        for (float x : {.6f, 5.4f}) w.quadUV({x, 1, .06f}, {x + 2, 1, .06f}, {x + 2, 2.9f, .06f}, {x, 2.9f, .06f}, {.5f, .6f, 2.6f, 2.6f});
        w.st = wn;
        for (int j = 0; j < 2; j++)
          for (int i = 0; i < 3; i++) {
            float x = .8f + i * 2.3f, y = 6.4f + j * 3.6f;
            w.quadUV({x, y, .06f}, {x + 1.7f, y, .06f}, {x + 1.7f, y + 2.4f, .06f}, {x, y + 2.4f, .06f},
                     {i * 3.2f, j * 3.9f, i * 3.2f + 1.6f, j * 3.9f + 3.5f});
          }
      }
      {
        Poly q = {{531.5f, -697}, {563, -697}, {567, -712}, {567, z0}, {543, z0}, {531.5f, -735}};
        for (size_t i = 0; i < 6; i++) lobby(q[i], q[(i + 1) % 6], C, 8.6f, S(0x24262a, M_METAL, .3f, 0, .5f), (int)i, i == 3);
        solidP(q, 0, C + 8.6f);
        prism(q, C + 8.6f, 196, curtain(0x14161a, 3), 17);
        Poly u = {{543, -701}, {559, -701}, {563, -714}, {563, z0 + 3}, {546, z0 + 3}, {538, -733}};
        prism(u, 196, 218, curtain(0x14161a, 3), 19);
        if (nr) ribs(q[4], q[5], C + 8.6f, 196, 3.2f, .1f, .3f, S(0x3a3c40, M_METAL, .3f));
      }
      plain(502, 529.5f, -711, z1, 52, 0x8a5a44, 7, 0xc8bca2, 141, 1);
      plain(569, 603, z0, z1, 102, 0xb0a288, 2, 0xc8bca2, 143, 7);
    }

    // ---- the circle: a column in the middle of the traffic, a curved white museum piece, the big hotel sign over the park ----
    void circle(const Block &b) {
      keep.push_back({268, 292, -905, -840});
      street(b);
      const vec3 o{264, 0, -912};
      Finish wh = S(0xd8d6ce, M_STONE, .6f, 0, 1);
      // island with ringed steps, rim, fountains and the column with its rostra and the navigator on top
      cyl(o, C + .02f, 4.6f, 4.5f, 40, S(0xb4aca0, M_STONE, .7f, 0, 1), SF_CONCRETE);
      cyl(o + vec3{0, C, 0}, .45f, 3.2f, 3.1f, 36, granite(0x9a948c), SF_CONCRETE);
      cyl(o + vec3{0, C + .45f, 0}, .5f, 2.4f, 2.3f, 30, granite(0x8a847c), SF_CONCRETE);
      box(o + vec3{-1.3f, C + .95f, -1.3f}, o + vec3{1.3f, 4.2f, 1.3f}, granite(0xa09a92), SF_CONCRETE);
      box(o + vec3{-1.6f, 4.2f, -1.6f}, o + vec3{1.6f, 4.6f, 1.6f}, granite(0xa09a92));
      column(o + vec3{0, 4.6f, 0}, 15.2f, .85f, granite(0xa8a29a));
      if (nr) {
        k.solid(SOL_CYL, o, {.9f, 0, .9f}, 0, 4, 22, 22, SF_CONCRETE);
        for (float y : {8.f, 11.f, 14.f})
          for (float e : {-1.f, 1.f}) {
            m.st = bronze();
            m.cyl(o + vec3{0, y, 0}, o + vec3{e * 1.9f, y + .25f, 0}, .32f, .08f, 8);
          }
        m.st = gold();
        for (int i = 0; i < 4; i++) {
          float a = TAU * i / 4 + PI / 4;
          jet(o + vec3{cosf(a) * 2.8f, C + .46f, sinf(a) * 2.8f});
        }
        std::vector<vec3> r;
        for (int i = 0; i <= 20; i++) {
          float a = TAU * i / 20;
          r.push_back(o + vec3{cosf(a) * 3.12f, C + .46f, sinf(a) * 3.12f});
        }
        k.rail(r, SF_CONCRETE, "Circle Ledge");
      }
      figure(o + vec3{0, 19.8f, 0}, PI / 2, 1.9f, S(0xc8c4ba, M_STONE, .7f), standing(), true);
      // the white building: a shallow curve facing the column, lollipop arcade at its foot, portholes up its edges, loggia on top
      auto xw = [](float z) { return 277.6f + .1853f * (z + 903) + 1.2f; };
      Poly p = {{xw(-860), -860}, {322, -860}, {322, -897.5f}};
      const int na = nr ? 14 : 6;
      float a0 = atan2f(-897.5f + 912, 297.f - 264), a1 = atan2f(-880.8f + 912, xw(-880.8f) - 264);
      for (int i = 0; i <= na; i++) {
        float a = lerp(a0, a1, (float)i / na);
        p.push_back({264 + cosf(a) * 36, -912 + sinf(a) * 36});
      }
      const float H = 43;
      for (size_t i = 0; i < p.size(); i++) wall(p[i], p[(i + 1) % p.size()], i < 3 || i + 1 == p.size() ? C : 5.6f, H, wh);
      lid(p, H, roofing());
      if (nr)
        for (size_t i = 1; i + 1 < p.size(); i++) k.solidPoly({p[0], p[i], p[i + 1]}, 0, H, SF_CONCRETE);
      course(p, 5.4f, .7f, .3f, wh);
      course(p, 38, .5f, .25f, wh);
      course(p, H - .6f, .9f, .3f, wh);
      {
        float L = 36 * (a1 - a0);
        int n = 9;
        for (int i = 0; i < n; i++) {
          float a = lerp(a0, a1, (i + .5f) / n);
          vec3 c{264 + cosf(a) * 35.8f, C, -912 + sinf(a) * 35.8f}, d{-cosf(a), 0, -sinf(a)}, s{-sinf(a), 0, cosf(a)};
          m.st = wh;
          m.cyl(c, c + vec3{0, 3.2f, 0}, .28f, .24f, nr ? 10 : 5, false);
          m.cyl(c + vec3{0, 3.9f, 0} - d * .2f, c + vec3{0, 3.9f, 0} + d * .2f, .95f, .95f, nr ? 24 : 8);
          m.st = S(0x3a6a4a, M_STONE, .3f);
          m.cyl(c + vec3{0, 3.9f, 0} + d * .2f, c + vec3{0, 3.9f, 0} + d * .22f, .55f, .55f, nr ? 20 : 6);
          MB w = k.facade(c + d * .25f - s * (L / n * .5f), s, d);
          Arch g{L / n * .5f, L / n * .36f, 38.8f, 41, L / n * .36f};
          pane(w, g, .02f, curtain(0x3a3630, 1));
          archTrim(w, g, .2f, .25f, wh);
          if (nr)
            for (int j = 0; j < 9; j++)
              if (i == 0 || i == n - 1 || j == 0 || j == 8) {
                m.st = dark();
                vec3 q = c + d * .22f + vec3{0, 7.6f + j * 3.5f, 0};
                m.cyl(q, q + d * .05f, .42f, .42f, 14);
                m.st = wh;
                hoop(q + d * .05f, s, {0, 1, 0}, .5f, .07f, 14);
              }
        }
        m.st = dark();
        for (int i = 0; i < na; i++) {
          vec2 e = p[3 + i], f = p[4 + i];
          vec2 in = norm(e - vec2{264, -912}) * 1.2f;
          m.quad({e.x + in.x, C, e.y + in.y}, {f.x + in.x, C, f.y + in.y}, {f.x + in.x, 5.6f, f.y + in.y}, {e.x + in.x, 5.6f, e.y + in.y});
        }
      }
      for (size_t i : {(size_t)2, p.size() - 1}) {  // the two straight sides: portholes down the edges, show windows and posters at the pavement
        MB w = fr(p[i], p[(i + 1) % p.size()], C);
        float L = len(p[(i + 1) % p.size()] - p[i]);
        int n = (int)(L / 5);
        for (int j = 0; j < n; j++) {
          float x = L * (j + .5f) / n;
          if (j % 2) {
            decal(w, {x - 1.1f, 1.1f, .06f}, {2.2f, 0, 0}, {0, 2.4f, 0}, tPost[j % 3], .03f);
            continue;
          }
          Arch g{x, 1.5f, .4f, 2.9f, 1.5f};
          pane(w, g, .05f, curtain(0x3a3630, 1), nullptr, j * 9.f);
          if (nr) archTrim(w, g, .25f, .2f, wh);
          Arch t{x, 1.5f, 38.8f, 41, 1.5f};
          pane(w, t, .05f, curtain(0x3a3630, 1));
        }
        if (nr)
          for (int j = 0; j < 9; j++)
            for (float x : {1.f, 2.6f, L - 2.6f, L - 1}) {
              if (j && j < 8 && fabsf(x - L * .5f) < L * .5f - 2) continue;
              float y = 7.6f + j * 3.5f;
              w.st = dark();
              w.cyl({x, y, 0}, {x, y, .05f}, .42f, .42f, 14);
            }
      }
      // forecourt: a curved bench of granite that begs to be ground
      if (nr) {
        std::vector<vec3> r;
        for (int i = 0; i <= 12; i++) {
          float a = lerp(a0 + .10f, a1 - .10f, i / 12.f);
          r.push_back({264 + cosf(a) * 28.5f, C + .46f, -912 + sinf(a) * 28.5f});
        }
        for (int i = 0; i < 12; i++) {
          vec3 c = (r[i] + r[i + 1]) * .5f, d = r[i + 1] - r[i];
          float L = len(d), yaw = atan2f(d.z, d.x);
          MB w = k.mb();
          w.X = mAt({c.x, C, c.z}, yaw);
          w.st = granite(0x55524e);
          w.bbox({-L * .5f - .06f, 0, -.35f}, {L * .5f + .06f, .46f, .35f}, 4);
          k.solid(SOL_BOX, c, {L * .5f + .05f, 0, .35f}, yaw, 0, C + .46f, C + .46f, SF_CONCRETE, true);
        }
        for (auto &q : r) {
          vec3 d = norm(vec3{264, 0, -912} - vec3{q.x, 0, q.z}) * .33f;
          q = q + d;
        }
        k.rail(r, SF_CONCRETE, "Circle Bench");
      }
      // hotel with the red letters on its roof
      {
        Poly q = rc(344, 386, -897.5f, -858);
        shopRow(q[0], q[1], C, 5.1f, 0xc8bca2, 81);
        shopRow(q[2], q[3], C, 5.1f, 0xc8bca2, 83);
        for (int i : {1, 3}) wall(q[i], q[(i + 1) & 3], C, C + 5.1f, S(0xa08a70, M_BRICK, .9f));
        solidP(q, 0, 6);
        tower({{q, 62}, {rc(349, 381, -897.5f, -860), 104}, {rc(354, 376, -893, -864), 134}}, C + 5.1f, face(0xb09a80, 1), S(0xc8bca2, M_STONE, .8f, 0, .5f),
              21, 3.2f, .8f, .35f, 6.8f);
        MB w = k.facade({379, 134, -894}, {-1, 0, 0}, {0, 0, -1});
        w.st = iron();
        if (nr)
          for (int i = 0; i <= 8; i++) {
            w.cyl({i * 3.5f, 0, -.4f}, {i * 3.5f, 6.4f, -.4f}, .1f, .1f, 4, false);
            w.cyl({i * 3.5f, 0, -3}, {i * 3.5f, 5, -.4f}, .08f, .08f, 4, false);
          }
        decal(w, {0, 1.2f, 0}, {28, 0, 0}, {0, 4.8f, 0}, tSussex, .5f);
      }
      plain(324, 342, -897.5f, -858, 72, 0x9a8a74, 1, 0xc8bca2, 151, 4);
      plain(388, 427, -897.5f, -847.5f, 92, 0xb8a486, 2, 0xc8bca2, 153, 7, 62, 5);
      plain(xw(-858) + 1, 330, -858, -847.5f, 34, 0x7a4636, 0, 0xc8bca2, 157, 1);
      plain(332, 386, -856, -847.5f, 48, 0x8a7a66, 6, 0xc8bca2, 159, 1);
    }
    // ======== Central Park =================================================
    // The plan. Every path is a smoothed centre line with a width. A one-metre map made from them tells the ground what it is paved with and the trees where
    // not to stand.
    static vec2 mid(vec2 a, vec2 b, float t) { return a + (b - a) * t; }
    using Way = KitWay;
    static std::vector<Way> plan() {
      std::vector<Way> o = {{7.4f, true, {{440, -946},  {530, -948},  {600, -945},  {680, -944},  {722, -954},  {744, -984},  {738, -1020},
                                          {718, -1060}, {711, -1110}, {712, -1160}, {715, -1225}, {713, -1290}, {702, -1345}, {670, -1380},
                                          {610, -1393}, {540, -1391}, {470, -1392}, {400, -1386}, {346, -1364}, {318, -1318}, {309, -1260},
                                          {313, -1190}, {311, -1120}, {315, -1060}, {318, -1010}, {332, -972},  {370, -951},  {440, -946}}},
                            {6.4f, true, {{440, -922}, {440, -946}}},
                            {6.4f, true, {{616, -922}, {613, -936}, {606, -945}}},
                            {6.4f, true, {{275, -975}, {296, -978}, {322, -992}}},
                            {6.4f, true, {{781, -975}, {762, -977}, {744, -984}}},
                            {6.2f,
                             true,
                             {{275, -1190},
                              {313, -1187},
                              {380, -1180},
                              {450, -1172},
                              {502, -1161},
                              {544, -1161},
                              {584, -1161},
                              {640, -1165},
                              {712, -1160},
                              {742, -1160},
                              {781, -1160}}},
                            {10.5f, false, {{544, -1062}, {544, -1100}, {544, -1134}}},  // the mall
                            {3.4f, false, {{616, -945}, {606, -962}, {598, -990}, {600, -1022}, {612, -1050}, {634, -1066}, {649, -1059}}},
                            {3.4f, false, {{704, -1004}, {708, -985}, {702, -962}, {726, -946}, {760, -938}}},
                            {3.2f, false, {{612, -1050}, {585, -1052}, {544, -1062}}},
                            {3.2f, false, {{318, -968}, {345, -1002}, {398, -1026}, {470, -1044}, {520, -1056}, {544, -1062}}},
                            {3.0f, false, {{345, -1002}, {338, -1050}, {338, -1108}, {378, -1138}, {440, -1138}, {478, -1112}, {480, -1072}, {470, -1044}}},
                            {3.0f, false, {{440, -946}, {432, -985}, {398, -1026}}},
                            {3.0f, false, {{532, -1246}, {532, -1274}, {516, -1318}, {470, -1348}, {420, -1360}, {400, -1386}}},
                            {3.0f, false, {{556, -1246}, {596, -1256}, {626, -1286}, {640, -1316}, {666, -1332}, {704, -1343}}},
                            {3.0f, false, {{275, -1232}, {309, -1230}, {334, -1223.6f}, {390, -1226}, {440, -1240}, {500, -1250}, {532, -1254}, {556, -1250}}},
                            {3.0f, false, {{550, -1086}, {600, -1088}, {624, -1102}}},
                            {3.0f, false, {{656, -1112}, {690, -1114}, {742, -1115}}},
                            {3.0f, false, {{540, -948}, {528, -968}, {530, -986}}},
                            {3.0f, false, {{598, -990}, {576, -1000}, {552, -1005}}},
                            {2.8f, false, {{458, -1172}, {458, -1203}}},
                            {3.2f, false, {{640, -1122}, {640, -1165}}}};
      for (auto &w : o) {
        std::vector<vec2> c = w.p, q;
        int n = (int)c.size();
        for (int i = 0; i + 1 < n; i++) {
          vec2 a = c[std::max(0, i - 1)], b = c[i], d = c[i + 1], e = c[std::min(n - 1, i + 2)];
          if (w.road && n > 20 && !i) a = c[n - 2];
          if (w.road && n > 20 && i == n - 2) e = c[1];
          int m = std::max(1, (int)(len(d - b) / 2.8f));
          for (int j = 0; j < m; j++) {
            float t = (float)j / m, t2 = t * t, t3 = t2 * t;
            q.push_back((b * 2 + (d - a) * t + (a * 2 - b * 5 + d * 4 - e) * t2 + (b * 3 - a - d * 3 + e) * t3) * .5f);
          }
        }
        q.push_back(c.back());
        w.p = q;
      }
      return o;
    }
    static const std::vector<Way> &ways() {
      static const std::vector<Way> w = plan();
      return w;
    }
    enum { PATH = 1, ROAD = 2, KEEP = 4 };  // KEEP: no trees
    struct Raster {
      static constexpr int NX = 508, NZ = 500;
      std::vector<uint8_t> c;
      Raster() : c(NX * NZ, 0) {
        auto disc = [&](vec2 p, float r, int f) {
          for (int j = (int)(p.y - r - PARK_Z0) - 1; j <= p.y + r - PARK_Z0; j++)
            for (int i = (int)(p.x - r - PARK_X0) - 1; i <= p.x + r - PARK_X0; i++)
              if (i >= 0 && j >= 0 && i < NX && j < NZ && len(vec2{PARK_X0 + i + .5f, PARK_Z0 + j + .5f} - p) <= r) c[j * NX + i] |= f;
        };
        for (auto &w : ways())
          for (size_t i = 0; i + 1 < w.p.size(); i++)
            for (float t : {0.f, .33f, .67f}) {
              vec2 p = mid(w.p[i], w.p[i + 1], t);
              disc(p, w.w * .5f, w.road ? ROAD : PATH);
              disc(p, w.w * .5f + (w.road ? 2.6f : 1.9f), KEEP);
            }
        for (vec3 q : {vec3{532, -1005, 23}, {640, -1110, 14}, {650, -1302, 9},  {510, -1082, 13}, {458, -1213, 13}, {768, -937, 14},
                       {287, -936, 13},      {334, -1216, 7},  {594, -1005, 9},  {676, -1032, 30}, {535, -1185, 12}, {544, -1160, 28},
                       {544, -1186, 24},     {544, -1212, 24}, {544, -1232, 18}, {759, -1115, 28}, {506, -958, 9},   {470, -958, 5},
                       {479, -958, 5},       {488, -958, 5},   {522, -958, 6},   {531, -957, 6},   {540, -956, 6},   {430, -1288, 26}})
          disc({q.x, q.y}, q.z, KEEP);
      }
      int at(float x, float z) const {
        int i = (int)floorf(x - PARK_X0), j = (int)floorf(z - PARK_Z0);
        return i < 0 || j < 0 || i >= NX || j >= NZ ? 0 : c[j * NX + i];
      }
    };
    static const Raster &raster() {
      static const Raster r;
      return r;
    }
    static float lawn(float x, float z) {
      auto e = [&](float cx, float cz, float rx, float rz) {
        float a = (x - cx) / rx, b = (z - cz) / rz;
        return a * a + b * b;
      };
      return std::min({e(408, -1086, 58, 40), e(430, -1288, 42, 34), e(650, -1230, 30, 24)});
    }  // below 1 on the open meadows
    // Rock outcrops: x, z, radius, height.
    static const std::vector<vec4> &rocks() {
      static const std::vector<vec4> r = {{478, -1012, 9, 2.4f}, {588, -1066, 7, 1.9f}, {700, -1052, 7.5f, 2.2f}, {604, -1352, 11, 3},
                                          {340, -1336, 8, 2},    {738, -1236, 9, 2.6f}, {404, -988, 7, 1.7f},     {506, -1128, 6.5f, 1.8f},
                                          {462, -976, 5, 1.2f},  {574, -968, 6, 1.5f},  {680, -1200, 8, 2.2f},    {360, -1290, 7, 1.8f},
                                          {556, -1318, 9, 2.4f}, {298, -1100, 6, 1.6f}, {762, -1040, 8, 2.4f},    {618, -1232, 6, 1.6f}};
      return r;
    }

    vec4 cell{0, 0, 0, 0};  // the park tile being built: x0 x1 z0 z1
    bool in(float x, float z) const { return x >= cell.x && x < cell.y && z >= cell.z && z < cell.w; }
    static float gy(float x, float z) { return inPark(x, z) ? terrainY(x, z) : CURB; }
    static vec3 on(float x, float z, float h = 0) { return {x, gy(x, z) + h, z}; }

    void ground() {
      float x0 = std::max(cell.x, PARK_X0), x1 = std::min(cell.y, PARK_X1), z0 = cell.z, z1 = std::min(cell.w, PARK_Z1), st = nr ? 2.f : 14.f;
      int nx = (int)ceilf((x1 - x0) / st), nz = (int)ceilf((z1 - z0) / st);
      const Raster &ra = raster();
      std::vector<uint32_t> id;
      m.st = S(0x5a6a34, M_GRASS, .95f);
      for (int j = 0; j <= nz; j++)
        for (int i = 0; i <= nx; i++) {
          float x = lerp(x0, x1, (float)i / nx), z = lerp(z0, z1, (float)j / nz), xs = clampf(x, PARK_X0 + .01f, PARK_X1 - .01f),
                zs = std::min(z, PARK_Z1 - .01f);
          bool low = nr && ((ra.at(xs - .7f, zs - .7f) | ra.at(xs + .7f, zs - .7f) | ra.at(xs - .7f, zs + .7f) | ra.at(xs + .7f, zs + .7f)) & (PATH | ROAD));
          id.push_back(m.vert({x, terrainY(xs, zs) - (low ? .03f : nr ? 0 : .12f), z}, terrainN(xs, zs), {x, z}));
        }
      for (int j = 0; j < nz; j++)
        for (int i = 0; i < nx; i++) {
          uint32_t a = id[j * (nx + 1) + i], b = a + 1, c = a + nx + 1;
          m.tri(a, c, c + 1);
          m.tri(a, c + 1, b);
        }
      auto skirt = [&](uint32_t a, uint32_t b) {
        vec3 p = m.out->v[a].p, q = m.out->v[b].p, d{0, -1.2f, 0}, n = m.out->v[a].n;
        uint32_t i = m.vert(p, n, {p.x, p.z});
        m.vert(q, n, {q.x, q.z});
        m.vert(q + d, n, {q.x, q.z});
        m.vert(p + d, n, {p.x, p.z});
        m.tri(i, i + 1, i + 2);
        m.tri(i, i + 2, i + 3);
      };
      for (int i = 0, e = nz * (nx + 1); i < nx; i++) {
        skirt(id[i + 1], id[i]);
        skirt(id[e + i], id[e + i + 1]);
      }
      for (int j = 0, w = nx + 1; j < nz; j++) {
        skirt(id[j * w], id[(j + 1) * w]);
        skirt(id[(j + 1) * w + nx], id[j * w + nx]);
      }  // hides the seam between near and far tiles
      if (dist2(POND) < 1) {
        m.st = S(0x31473c, M_RIVER, .05f, 0, .15f);
        int n = nr ? 48 : 16;
        for (int i = 0; i < n; i++) {
          float a = TAU * i / n, b = TAU * (i + 1) / n;
          uint32_t v = m.vert({POND.x, POND_Y, POND.y}, {0, 1, 0}, POND);
          for (float t : {a, b}) m.vert({POND.x + cosf(t) * 46, POND_Y, POND.y + sinf(t) * 46}, {0, 1, 0}, {POND.x + cosf(t) * 46, POND.y + sinf(t) * 46});
          m.tri(v, v + 2, v + 1);
        }
      }
    }
    float dist2(vec2 c) const { return in(c.x, c.y) ? 0.f : 2.f; }
    void strips() {
      for (auto &w : ways()) {
        int nx = nr ? std::max(2, (int)ceilf(w.w / 1.9f)) : 1, step = nr ? 1 : 4, n = (int)w.p.size();
        auto side = [&](int i) {
          vec2 a = w.p[std::max(0, i - 1)], b = w.p[std::min(n - 1, i + 1)];
          if (n > 200 && (i == 0 || i == n - 1)) {
            a = w.p[n - 2];
            b = w.p[1];
          }
          vec2 d = norm(b - a);
          return vec2{-d.y, d.x};
        };
        const float lift = nr ? (w.road ? .012f : .006f) : .10f;
        Finish f = w.road ? S(0x45444a, M_ASPHALT, .9f) : w.w > 9 ? S(0x8d857a, M_PAVER, .8f) : S(0x77726a, M_ASPHALT, .9f);
        for (int i = 0; i + 1 < n; i += step) {
          int j = std::min(n - 1, i + step);
          vec2 a = w.p[i], b = w.p[j], c = (a + b) * .5f;
          if (!in(c.x, c.y)) continue;
          vec2 sa = side(i), sb = side(j);
          auto row = [&](float t, float up, float out = 0) {
            vec2 p = a + sa * t, q = b + sb * t;
            float dn = nr ? up : .10f;
            uint32_t v = m.vert(on(p.x, p.y, dn), out != 0 ? vec3{sa.x, 0, sa.y} * out : terrainN(p.x, p.y), {p.x + dn, p.y + dn});
            m.vert(on(q.x, q.y, dn), out != 0 ? vec3{sb.x, 0, sb.y} * out : terrainN(q.x, q.y), {q.x + dn, q.y + dn});
            return v;
          };
          m.st = f;
          uint32_t v = 0;
          for (int s = 0; s <= nx; s++) {
            uint32_t u = row((s / (float)nx - .5f) * w.w, lift);
            if (s) {
              m.tri(v, v + 1, u + 1);
              m.tri(v, u + 1, u);
            }
            v = u;
          }
          if (!nr) continue;
          m.st = S(0x8a8578, M_STONE, .9f, 0, 1);
          for (float e : {-.5f, .5f}) {
            float o = w.w * e, o2 = o + (e < 0 ? -.16f : .16f);
            vec2 out = a + sa * (o + e * 1.4f), at = a + sa * o;
            if (raster().at(out.x, out.y) & (PATH | ROAD) || built(at.x, at.y)) continue;
            uint32_t x1 = row(o, lift + .015f), x2 = row(o2, lift + .015f), x3 = row(o2, lift + .015f, e * 2), x4 = row(o2, -.10f, e * 2);
            auto band = [&](uint32_t p, uint32_t q) {
              if (e < 0) std::swap(p, q);
              m.tri(p, p + 1, q + 1);
              m.tri(p, q + 1, q);
            };
            band(x1, x2);
            band(x3, x4);
          }  // stone edging
          if (w.road && w.w > 7) {
            m.st = S(0xd8d4c4, M_PAINT, .7f);
            for (float o : {-1.3f, 3.35f}) {
              uint32_t x1 = row(o, lift + .012f), x2 = row(o + .13f, lift + .012f);
              m.tri(x1, x1 + 1, x2 + 1);
              m.tri(x1, x2 + 1, x2);
            }
            if (i % 14 < 2) {
              uint32_t x1 = row(1.0f, lift + .012f), x2 = row(1.12f, lift + .012f);
              m.tri(x1, x1 + 1, x2 + 1);
              m.tri(x1, x2 + 1, x2);
            }
          }
        }
        if (nr)
          for (int i = 5; i + 5 < n; i += w.road ? 13 : 9) {
            vec2 s = side(i), p = w.p[i] + s * (w.w * .5f + .7f);
            bool alt = (i / 9) & 1;
            if (!w.road && alt) p = w.p[i] - s * (w.w * .5f + .7f);
            if (!in(p.x, p.y) || raster().at(p.x, p.y) & (PATH | ROAD) || built(p.x, p.y)) continue;
            lantern(on(p.x, p.y), 3.7f);
            if (w.road) continue;
            vec2 q = w.p[std::min(n - 1, i + 1)] + s * ((alt ? -1 : 1) * (w.w * .5f + .55f));
            if (!(raster().at(q.x, q.y) & (PATH | ROAD))) k.prop(PR_BENCH, on(q.x, q.y), atan2f(s.y, s.x) + (alt ? -PI / 2 : PI / 2) + PI);
          }
      }
    }
    // Places taken by a raised structure, where the terrain is not the walking surface.
    static bool built(float x, float z) {
      auto b = [&](float x0, float x1, float z0, float z1) { return x > x0 && x < x1 && z > z0 && z < z1; };
      return b(500, 586, -1174, -1138) || b(522, 562, -1246, -1170) || b(740, 779, -1140, -1090) || b(509, 556, -1022, -988) || len(vec2{x, z} - POND) < 47 ||
             len(vec2{x, z} - vec2{334, -1216}) < 6.6f || len(vec2{x, z} - vec2{768, -937}) < 12.5f || len(vec2{x, z} - vec2{287, -936}) < 11 ||
             len(vec2{x, z} - vec2{640, -1110}) < 11;
    }

    // ---- trees ----
    // Baked rather than instanced so that a thousand can stand at once: a tapering trunk, a few limbs and big cards of leaves. kind 0 spreading, 1 elm, 2 fir.
    void bigTree(float x, float z, float h, unsigned leaf, int seed, int kind) {
      Rng r(seed);
      vec3 b = on(x, z);
      float R0 = kind == 1 ? h * .34f : kind == 2 ? h * .2f : h * .30f;
      vec3 c = b + vec3{0, h * (kind == 1 ? .72f : .64f), 0}, e{R0, h * (kind == 1 ? .25f : .33f), R0};
      if (!nr) {
        if (kind == 2) {
          m.st = S(leaf, M_LEAF, .9f, 0, 1);
          m.cyl(b + vec3{0, h * .1f, 0}, b + vec3{0, h, 0}, R0, .1f, 5, false);
          return;
        }
        m.st = S(0x51443a, M_WOOD, .95f, 0, 1);
        m.cyl(b, b + vec3{0, h * .5f, 0}, h * .03f, h * .02f, 3, false);
        m.crown(c, e, rgb(leaf), (float)seed);
        return;
      }
      m.st = S(kind == 2 ? 0x4a3424 : 0x51443a, M_WOOD, .95f, 0, 1);
      float rt = h * .027f;
      vec3 lean{r.r(-.05f, .05f) * h, 0, r.r(-.05f, .05f) * h}, t1 = b + vec3{0, h * .38f, 0} + lean;
      m.cyl(b - vec3{0, .3f, 0}, b + vec3{0, .5f, 0} + lean * .05f, rt * 1.7f, rt * 1.05f, 8, false);
      m.cyl(b + vec3{0, .5f, 0} + lean * .05f, t1, rt * 1.05f, rt * .8f, 8, false);
      if (kind == 2) {
        m.cyl(t1, b + vec3{0, h * .98f, 0}, rt * .8f, .02f, 5, false);
        for (int i = 0; i < 8; i++) {
          float t = i / 8.f, w = R0 * (1 - t) * r.r(.92f, 1.1f) + .25f;
          vec3 q = b + vec3{0, h * (.13f + .80f * t), 0};
          m.st = S(rgb(leaf) * r.r(.75f, 1.15f), M_LEAF, .9f, 0, 1);
          uint32_t v0 = (uint32_t)m.out->v.size();
          m.cyl(q, q + vec3{0, h * .20f, 0}, w, .10f, 9, false);
          m.cyl(q + vec3{0, h * .02f, 0}, q + vec3{0, h * .17f, 0}, w * .8f, .06f, 9, false);
          for (size_t v = v0; v < m.out->v.size(); v++) m.out->v[v].uv = m.out->v[v].uv * 1.7f;
        }
        leaves(b + vec3{0, h * .35f, 0}, {R0 * .85f, h * .22f, R0 * .85f}, 22, .5f, leaf, r);
      } else {
        int n = kind == 1 ? 6 : 5;
        for (int i = 0; i < n; i++) {
          float a = TAU * i / n + r.r(-.4f, .4f), q = r.r(.45f, .75f);
          vec3 t2 = lerp(t1, c, r.r(.2f, .5f)) + vec3{cosf(a) * R0 * q * .6f, 0, sinf(a) * R0 * q * .6f},
               t3 = c + vec3{cosf(a) * R0 * q, e.y * r.r(.0f, .5f), sinf(a) * R0 * q};
          m.cyl(t1 - vec3{0, h * .04f * (i & 1), 0}, t2, rt * .5f, rt * .32f, 5, false);
          m.cyl(t2, t3, rt * .32f, rt * .1f, 4, false);
        }
        leaves(c, e, 92, h * .066f, leaf, r);
        leaves(c + vec3{0, e.y * .1f, 0}, e * .70f, 34, h * .075f, leaf, r);
      }
      k.solid(SOL_CYL, b, {rt * 1.15f, 0, rt * 1.15f}, 0, b.y - .5f, b.y + h * .5f, b.y + h * .5f, SF_WOOD);
      if (kind != 2 && r.chance(.75f)) litter(x + r.r(-1.5f, 1.5f), z + r.r(-1.5f, 1.5f), R0 * .85f, leaf, r);
    }
    // Fallen leaves: small cutout cards lying on the slope, thickest near (x, z).
    void litter(float x, float z, float s, unsigned c, Rng &r) {
      int n = (int)(s * 9);
      for (int i = 0; i < n; i++) {
        float a = r.r(0, TAU), q = s * 1.35f * r.f(), px = x + cosf(a) * q, pz = z + sinf(a) * q, e = r.r(.22f, .42f), t = r.r(0, TAU);
        if (built(px, pz) || !inPark(px, pz)) continue;
        vec3 nn = terrainN(px, pz), u = norm(cross(nn, vec3{cosf(t), 0, sinf(t)})) * e, w = cross(norm(u), nn) * e, p = on(px, pz, .03f + .004f * (i & 3));
        m.st = S(rgb(c) * r.r(.62f, .95f), M_LEAF, .9f, 0, .25f);
        vec2 o{(float)r.i(9), (float)r.i(9)};
        uint32_t v = m.vert(p - u - w, nn, o);
        m.vert(p + u - w, nn, {o.x + 1, o.y});
        m.vert(p + u + w, nn, {o.x + 1, o.y + 1});
        m.vert(p - u + w, nn, {o.x, o.y + 1});
        m.tri(v, v + 1, v + 2);
        m.tri(v, v + 2, v + 3);
      }
    }
    static unsigned autumn(Rng &r, float x, float z) {
      static const unsigned c[] = {0xd8a02a, 0xc8702a, 0xa83c26, 0xe0b63e, 0x8f8a2c, 0x64802e, 0xc05a24, 0x567a2c};
      float t = .5f + .5f * sinf(x * .021f + 1) * sinf(z * .026f);
      return c[(int)(t * 5.9f + r.r(0, 2.99f)) % 8];
    }
    void woods() {
      const Raster &ra = raster();
      const float g = 10.5f;
      for (int j = (int)floorf(cell.z / g); j <= (int)floorf(cell.w / g); j++)
        for (int i = (int)floorf(cell.x / g); i <= (int)floorf(cell.y / g); i++) {
          Rng r((unsigned)i * 73856093u ^ (unsigned)j * 19349663u);
          float x = (i + r.r(.1f, .9f)) * g, z = (j + r.r(.1f, .9f)) * g;
          if (!in(x, z) || !inPark(x, z) || x < PARK_X0 + 2.5f || x > PARK_X1 - 2.5f || z > PARK_Z1 - 2.5f || ra.at(x, z) & (PATH | ROAD | KEEP) || z < -1402)
            continue;
          if (len(vec2{x, z} - POND) < 49 || lawn(x, z) < 1) continue;
          bool rk = false;
          for (vec4 q : rocks()) rk |= len(vec2{x - q.x, z - q.y}) < q.z;
          if (rk) continue;
          float d = .5f + .5f * sinf(x * .033f + 2) * sinf(z * .039f + .5f);
          if (!r.chance(lerp(.42f, 1.f, d))) continue;
          int kind = r.chance(.07f) ? 2 : r.chance(.15f) ? 1 : 0;
          bigTree(x, z, kind == 2 ? r.r(9, 14) : r.r(9, 15), kind == 2 ? 0x34502c : autumn(r, x, z), r.i(1 << 20), kind);
        }
      for (int s : {-1, 1})
        for (int row = 0; row < 2; row++)
          for (int i = 0; i < 9; i++) {
            float x = 544 + s * (7.4f + row * 6.5f), z = -1066 - i * 8.6f - row * 4.3f;
            if (z < -1136 || !in(x, z) || (ra.at(x, z - 1) | ra.at(x, z + 1)) & PATH) continue;
            Rng r(i * 31 + row * 7 + s);
            bigTree(x, z, r.r(14, 16.5f), r.chance(.7f) ? 0xe0b030 : 0xc88a2a, 900 + i * 4 + row * 2 + s, 1);
            if (nr && !row && !((raster().at(544 + s * 6.6f, z + 5.2f) | raster().at(544 + s * 6.6f, z + 3.4f)) & PATH)) {
              float bx = x - s * 1.5f;
              k.prop(PR_BENCH, on(bx, z + 4.3f), s > 0 ? PI / 2 : -PI / 2);
            }
          }
      if (nr) {
        Rng r((unsigned)(cell.x * 7 + cell.z));
        for (int i = 0; i < 26; i++) {
          float x = r.r(cell.x, cell.y), z = r.r(cell.z, cell.w);
          if (!inPark(x, z) || ra.at(x, z) & (PATH | ROAD) || built(x, z) || lawn(x, z) < .8f) continue;
          litter(x, z, r.r(1.4f, 2.8f), autumn(r, x, z), r);
        }
      }
    }

    // ---- schist ----
    void outcrop(vec4 q, int seed) {  // tilted slabs, each a little smaller than the one below; drawn exactly as they collide
      Rng r(seed);
      float lo = 1e9f;
      for (int i = 0; i < 8; i++) lo = std::min(lo, gy(q.x + cosf(i * .785f) * q.z, q.y + sinf(i * .785f) * q.z));
      float y = gy(q.x, q.y);
      vec2 c{q.x, q.y}, dr{r.r(-.16f, .16f) * q.z, r.r(-.16f, .16f) * q.z};
      float ph = r.r(0, 6);
      int n = q.w > 2 ? 4 : 3;
      Finish f = S(0x7a766e, M_ROCK, .9f);
      for (int l = 0; l < n; l++) {
        float R = q.z * (1 - .21f * l), t = y + q.w * (l + 1) / n - (l ? 0 : .1f);
        Poly p;
        for (int i = 0; i < 6; i++) {
          float a = ph - TAU * i / 6 + r.r(-.22f, .22f), e = R * r.r(.72f, 1.02f);
          p.push_back({c.x + cosf(a) * e * 1.2f, c.y + sinf(a) * e * .82f});
        }
        c = c + dr;
        Poly in;
        vec2 m0{0, 0};
        for (vec2 v : p) m0 = m0 + v * (1 / 6.f);
        for (vec2 v : p) in.push_back(mid(v, m0, .10f));
        m.st = f;
        for (int i = 0; i < 6; i++) {
          vec2 a = p[i], b = p[(i + 1) % 6], a2 = in[i], b2 = in[(i + 1) % 6];
          float y0 = l ? t - q.w / n - .4f : lo - 1;
          m.quad({a.x, y0, a.y}, {b.x, y0, b.y}, {b.x, t - .16f, b.y}, {a.x, t - .16f, a.y});
          m.quad({a.x, t - .16f, a.y}, {b.x, t - .16f, b.y}, {b2.x, t, b2.y}, {a2.x, t, a2.y});
        }
        lid(in, t, f);
        if (nr) k.solidPoly(p, lo - 1, t - .02f, SF_CONCRETE);
      }
    }
    void launchRock() {  // a whaleback of bare rock beside the drive: run up it with enough speed and it throws you
      const vec3 c = on(506, -958);
      const float L = 7, w = 3.2f, h = 2.3f;
      float y0 = gy(499, -958) - .02f;
      Finish f = S(0x7a766e, M_ROCK, .9f);
      if (nr) k.solid(SOL_WEDGE, c, {L, 0, w}, 0, y0 - 1, y0, y0 + h, SF_CONCRETE);
      m.st = f;
      auto P = [&](float u, float v, float d) { return vec3{c.x + u, y0 + h * (u + L) / (2 * L) - d, c.z + v}; };
      m.quad(P(-L, w, 0), P(L, w, 0), P(L, -w, 0), P(-L, -w, 0));
      Rng r(4);
      vec3 pa[2], pb[2];
      const int n = 9;
      for (int s = 0; s < 2; s++) {
        float e = s ? w : -w;
        for (int i = 0; i <= n; i++) {
          float u = lerp(-L, L, (float)i / n), o = r.r(.5f, 1.4f) * (s ? 1 : -1);
          vec3 a = P(u, e, 0), b{c.x + u, gy(c.x + u, c.z + e + o) - .3f, c.z + e + o};
          if (i) m.quad(pa[s], a, b, pb[s]);
          pa[s] = a;
          pb[s] = b;
        }
      }
      m.quad(P(L, -w, 0), P(L, w, 0), pb[1], pb[0]);
    }

    // ---- the pond: stone arch bridge between two rocky points, jetty, boats, birds ----
    void bridge() {
      const vec3 o{676.5f, 0, -1031.5f}, d = yawDir(PI / 4), s{-d.z, 0, d.x};
      auto P = [&](float a, float e, float y) { return vec3{o.x, y, o.z} + d * a + s * e; };
      const float E = .30f, HL = 14.5f, W2 = 2.7f, RISE = 1.4f;
      auto deck = [&](float a) {
        float t = a / HL;
        return E + RISE * (1 - t * t);
      };
      Finish st = S(0x9a9184, M_STONE, .85f, 0, .7f), dk = S(0x77726a, M_ASPHALT, .9f), rk = S(0x7a766e, M_ROCK, .9f), gr = S(0x5a6a34, M_GRASS, .95f);
      for (float e : {-1.f, 1.f}) {
        float a0 = e < 0 ? -36 : 13.5f, a1 = e < 0 ? -13.5f : 33;
        float w0 = e < 0 ? 10 : 5, w1 = e < 0 ? 5 : 10;
        vec3 q[4] = {P(a0, w0, E), P(a1, w1, E), P(a1, -w1, E), P(a0, -w0, E)};
        m.st = gr;
        m.quad(q[0], q[1], q[2], q[3]);
        m.st = rk;
        for (int i = 0; i < 4; i++) {
          vec3 a = q[i], b = q[(i + 1) & 3], x{0, -2.2f, 0}, u = norm(cross(b - a, vec3{0, 1, 0})) * 1.1f;
          m.quad(a + x + u, b + x + u, b, a);
        }
        m.st = dk;
        float ae = e < 0 ? a0 - 2 : a1 + 1;
        m.quad(P(std::min(a0, ae), 1.7f, E + .02f), P(std::max(a1, ae), 1.7f, E + .02f), P(std::max(a1, ae), -1.7f, E + .02f),
               P(std::min(a0, ae), -1.7f, E + .02f));
        if (nr) {
          k.solidPoly({{q[0].x, q[0].z}, {q[1].x, q[1].z}, {q[2].x, q[2].z}, {q[3].x, q[3].z}}, -2, E, SF_GRASS);
          k.solid(SOL_BOX, P((a0 + a1) * .5f, 0, 0), {(a1 - a0) * .5f, 0, 1.7f}, PI / 4, -1, E + .01f, E + .01f, SF_CONCRETE);
          Rng r(e > 0 ? 3 : 8);
          for (int i = 0; i < 22; i++) {
            float t = r.f(), v = lerp(w0, w1, t) + r.r(-.1f, .9f);
            m.st = rk;
            m.roundBox(P(lerp(a0, a1, t), i & 1 ? v : -v, E - r.r(.3f, .9f)), {r.r(.5f, 1.4f), r.r(.4f, .8f), r.r(.5f, 1.2f)}, .25f);
          }
          for (int i = 0; i < 9; i++) {
            float a = r.r(a0 + 1, a1 - 2), v = (r.chance(.5f) ? 1 : -1) * r.r(3.4f, lerp(w0, w1, (a - a0) / (a1 - a0)) - .3f);
            if (i < 5) {
              m.st = rk;
              m.roundBox(P(a, v, E), {r.r(.4f, .9f), r.r(.3f, .7f), r.r(.4f, .9f)}, .25f);
            } else
              shrub(P(a, v, E), r.r(2.2f, 3.6f), i & 1 ? 0xb8862a : 0x6a7a2c, i + 40, 50);
          }
        }
      }
      const int n = nr ? 12 : 6;
      Arch ar{HL, 7.4f, -1.8f, -.75f, 2.0f};
      const int na = nr ? 14 : 6;
      for (int i = 0; i < n; i++) {
        float a = lerp(-HL, HL, (float)i / n), b = lerp(-HL, HL, (i + 1.f) / n), ya = deck(a), yb = deck(b);
        m.st = dk;
        m.quad(P(a, W2, ya), P(b, W2, yb), P(b, -W2, yb), P(a, -W2, ya));
        if (nr) {
          bool up = yb > ya;
          k.solid(SOL_WEDGE, P((a + b) * .5f, 0, 0), {(b - a) * .5f + .002f, 0, W2}, up ? PI / 4 : PI / 4 + PI, std::min(ya, yb) - 1, std::min(ya, yb),
                  std::max(ya, yb), SF_CONCRETE);
        }
        for (float e : {-1.f, 1.f}) {
          float i0 = e * W2, i1 = e * (W2 + .42f), H = .95f;
          m.st = st;
          m.quad(P(a, i0, ya), P(b, i0, yb), P(b, i0, yb + H), P(a, i0, ya + H));
          m.st = S(0xb0a898, M_STONE, .7f, 0, 1);
          m.quad(P(a, i0 - e * .05f, ya + H), P(b, i0 - e * .05f, yb + H), P(b, i1 + e * .05f, yb + H), P(a, i1 + e * .05f, ya + H));
          if (nr) {
            bool up = yb > ya;
            k.solid(SOL_WEDGE, P((a + b) * .5f, (i0 + i1) * .5f, 0), {(b - a) * .5f, 0, .21f}, up ? PI / 4 : PI / 4 + PI, std::min(ya, yb) - .6f,
                    std::min(ya, yb) + H, std::max(ya, yb) + H, SF_CONCRETE, true);
          }
        }
      }
      for (float e : {-1.f, 1.f}) {
        MB w = e > 0 ? k.facade(P(-HL, W2 + .42f, 0), d, s) : k.facade(P(HL, -W2 - .42f, 0), d * -1.f, s * -1.f);
        auto top = [&](float x) { return deck(x - HL) + .95f; };
        w.st = st;
        for (int i = 0; i < na; i++) {
          vec2 p = arcAt((float)i / na, ar.hw, ar.rise, false), q = arcAt((i + 1.f) / na, ar.hw, ar.rise, false);
          w.quad({ar.cx + p.x, ar.spring + p.y, 0}, {ar.cx + q.x, ar.spring + q.y, 0}, {ar.cx + q.x, top(ar.cx + q.x), 0}, {ar.cx + p.x, top(ar.cx + p.x), 0});
          if (e > 0) {
            w.st = S(0x7f776a, M_STONE, .9f, 0, .7f);
            float D = -2 * (W2 + .42f);
            w.quad({ar.cx + q.x, ar.spring + q.y, 0}, {ar.cx + p.x, ar.spring + p.y, 0}, {ar.cx + p.x, ar.spring + p.y, D}, {ar.cx + q.x, ar.spring + q.y, D});
            w.st = st;
          }
        }
        for (float x : {0.f, ar.cx + ar.hw}) {
          float x2 = x + ar.cx - ar.hw;
          w.quad({x, -1.8f, 0}, {x2, -1.8f, 0}, {x2, top(x2), 0}, {x, top(x), 0});
        }
        archTrim(w, ar, .55f, .10f, S(0xb0a898, M_STONE, .8f, 0, 1), false);
        if (nr) {
          std::vector<vec3> r;
          for (int i = 0; i <= n; i++) {
            float a = lerp(-HL, HL, (float)i / n);
            r.push_back(P(a, e * (W2 + .02f), deck(a) + .96f));
          }
          k.rail(r, SF_CONCRETE, "Pond Bridge");
        }
        for (float a : {-HL, HL})
          box(P(a, e * (W2 + .21f), 0) - vec3{.42f, 0, .42f}, P(a, e * (W2 + .21f), 0) + vec3{.42f, E + 1.35f, .42f}, st, SF_CONCRETE, true);
      }
    }
    void rowboat(vec3 p, float yaw, unsigned c) {
      MB w = k.mb();
      w.X = mAt(p, yaw);
      Finish f = S(c, M_CARPAINT, .5f);
      w.st = f;
      const float X[] = {-1.7f, -1.1f, 0, 1.0f, 1.9f}, B[] = {.45f, .62f, .68f, .52f, .04f}, T[] = {.40f, .34f, .32f, .38f, .52f};
      for (int i = 0; i < 4; i++)
        for (float e : {-1.f, 1.f}) {
          vec3 a{X[i], T[i], e * B[i]}, b{X[i + 1], T[i + 1], e * B[i + 1]}, a2{X[i], -.1f, e * B[i] * .55f}, b2{X[i + 1], -.1f, e * B[i + 1] * .55f};
          w.quad(a2, b2, b, a);
        }
      w.quad({X[0], -.1f, -.25f}, {X[0], -.1f, .25f}, {X[0], .4f, .45f}, {X[0], .4f, -.45f});
      w.st = S(0x8a6a44, M_WOOD, .8f);
      w.bbox({-1.7f, -.02f, -.4f}, {1.4f, .02f, .4f});
      for (float x : {-1.2f, 0.f, .9f}) w.bbox({x - .13f, .22f, -.58f}, {x + .13f, .26f, .58f});
      if (nr)
        for (float e : {-1.f, 1.f}) w.cyl({-.6f, .36f, e * .3f}, {1.2f, .42f, e * .45f}, .025f, .03f, 5, false);
    }
    void bird(vec3 p, float yaw, bool swan, unsigned c = 0xf4f2ea) {
      MB w = k.mb();
      w.X = mAt(p, yaw);
      float s = swan ? 1 : .55f;
      w.st = S(swan ? c : 0x6a5a44, M_PLAIN, .9f);
      w.ball(vec3{0, .10f, 0} * s, vec3{.42f, .22f, .24f} * s, 8, 5);
      w.ball(vec3{-.36f, .2f, 0} * s, vec3{.2f, .1f, .12f} * s, 6, 4);
      if (swan) {
        w.cyl({.32f, .15f, 0}, {.46f, .55f, 0}, .07f, .05f, 6, false);
        w.cyl({.46f, .55f, 0}, {.38f, .80f, 0}, .05f, .045f, 6, false);
        w.ball({.44f, .84f, 0}, {.12f, .07f, .07f}, 6, 4);
        w.st = S(0xe8842a, M_PLAIN, .6f);
        w.cyl({.54f, .83f, 0}, {.68f, .79f, 0}, .035f, .01f, 5);
      } else {
        w.st = S(0x1f5a3a, M_PLAIN, .5f);
        w.ball({.24f, .22f, 0}, {.09f, .08f, .07f}, 6, 4);
        w.st = S(0xd8b02a, M_PLAIN, .6f);
        w.box({.35f, .20f, 0}, {.05f, .015f, .03f});
      }
    }
    void shore() {  // boat hire on the west bank, reeds and stones round the edge
      Finish wd = S(0x8a6a48, M_WOOD, .85f);
      box({606, .20f, -1011.6f}, {620, .32f, -1009.4f}, wd, SF_WOOD);
      box({619, .20f, -1018.5f}, {621.6f, .32f, -1002.5f}, wd, SF_WOOD);
      if (nr) {
        for (vec2 q : {vec2{612, -1011.6f}, vec2{612, -1009.4f}, vec2{619.2f, -1018}, vec2{621.4f, -1018}, vec2{619.2f, -1003}, vec2{621.4f, -1003},
                       vec2{621.4f, -1010.5f}})
          cyl({q.x, -1.8f, q.y}, 2.7f, .11f, .10f, 8, wd, SF_WOOD);
        k.rail({{621.6f, .33f, -1018.5f}, {621.6f, .33f, -1002.5f}}, SF_WOOD, "Boat Jetty");
      }
      static const unsigned bc[] = {0x2a6a4a, 0xb8342a, 0x2a5a8a, 0xe0d8c0, 0x2a6a4a, 0xc88a2a};
      for (int i = 0; i < 6; i++)
        rowboat({i < 3 ? 623.6f : 617.2f - (i & 1) * .6f, POND_Y, i < 3 ? -1016 + i * 5.2f : -1019 + (i - 3) * 4.4f + (i > 4 ? 6.4f : 0)},
                i < 3 ? .2f * i : PI + .3f, bc[i]);
      rowboat({648, POND_Y, -988}, .9f, 0xb8342a);
      rowboat({668, POND_Y, -1000}, 2.6f, 0x2a5a8a);
      {
        float y = gy(592, -1006) + .1f;
        box({588, y - 1, -1009}, {594, y + 2.9f, -1003}, S(0x4a6a50, M_WOOD, .9f), SF_WOOD);
        hip(587, 595, -1010, -1002, y + 2.9f, y + 4.9f, 3.2f, S(0x5a4a40, M_ROOF));
        MB w = fr({594, -1003}, {594, -1009}, y);
        decal(w, {.3f, 2.05f, .05f}, {5.4f, 0, 0}, {0, .82f, 0}, tBoat, .04f);
        w.st = dark();
        w.quad({1.2f, .95f, .04f}, {4.8f, .95f, .04f}, {4.8f, 1.95f, .04f}, {1.2f, 1.95f, .04f});
        w.st = wd;
        w.bbox({1, .85f, 0}, {5, .95f, .5f});
      }
      if (!nr) return;
      Rng r(77);
      for (int i = 0; i < 70; i++) {
        float a = r.r(0, TAU), q = r.r(41.6f, 44.5f);
        vec3 p{POND.x + cosf(a) * q, 0, POND.y + sinf(a) * q};
        if ((a > 2.8f && a < 3.6f) || (a > 4.9f && a < 6.1f)) continue;
        p.y = gy(p.x, p.z);
        if (i % 4 == 0) {
          m.st = S(0x6f6b64, M_ROCK, .9f);
          m.roundBox(p, {r.r(.3f, .8f), r.r(.2f, .5f), r.r(.3f, .8f)}, .18f);
          continue;
        }
        for (int j = 0; j < 7; j++) {
          vec3 b = p + vec3{r.r(-.6f, .6f), -.1f, r.r(-.6f, .6f)}, t = b + vec3{r.r(-.2f, .2f), r.r(.9f, 1.7f), r.r(-.2f, .2f)}, s = yawDir(r.r(0, 6)) * .035f;
          m.st = S(rgb(0x8a7a3a) * r.r(.7f, 1.2f), M_PLAIN, .9f);
          m.quad(b - s, b + s, t + s * .3f, t - s * .3f);
        }
      }
      for (int i = 0; i < 9; i++) {
        float a = r.r(0, TAU), q = r.r(8, 30);
        bird({POND.x - 8 + cosf(a) * q, POND_Y, POND.y + 6 + sinf(a) * q * .8f}, r.r(0, 6), i < 3);
      }
    }

    // ---- the Saucer: an old skating rink poured into a bowl ----
    void saucer() {
      const float cx = 532, cz = -1005, y0 = .95f, D = 2, H = 1.6f, DK2 = 1.25f, R = (D * D + H * H) / (2 * H), am = asinf(D / R);
      const Poly in = cham(cx - 12, cx + 12, cz - 7, cz + 7, 4.2f);
      Finish con = S(0xb0aca4, M_STONE, .6f, 0, 1), dk = S(0x9a968e, M_STONE, .75f, 0, 1);
      auto off = [&](float s) {
        Poly p;
        int n = (int)in.size();
        for (int i = 0; i < n; i++) {
          vec2 a = in[(i + n - 1) % n], b = in[i], c = in[(i + 1) % n], d1 = norm(b - a), d2 = norm(c - b), n1{-d1.y, d1.x}, n2{-d2.y, d2.x}, h = norm(n1 + n2);
          p.push_back(b + h * (s / dot(h, n1)));
        }
        return p;
      };
      const int N = nr ? 10 : 4;
      lid(in, y0 + .006f, con);
      std::vector<Poly> ring;
      std::vector<float> hy, ny;
      for (int i = 0; i <= N; i++) {
        float a = am * i / N;
        ring.push_back(off(R * sinf(a)));
        hy.push_back(y0 + R - R * cosf(a));
        ny.push_back(a);
      }
      const Poly lip = ring.back(), out = off(D + 2 * DK2), foot = off(D + 2 * DK2 + 3.6f);
      int n = (int)in.size();
      for (int e = 0; e < n; e++) {
        int f = (e + 1) % n;
        vec2 dir = norm(in[f] - in[e]), nn{-dir.y, dir.x};
        vec3 o{nn.x, 0, nn.y};
        for (int i = 0; i < N; i++) {
          auto nm = [&](int q) { return vec3{-o.x * sinf(ny[q]), cosf(ny[q]), -o.z * sinf(ny[q])}; };
          vec2 a = ring[i][e], b = ring[i][f], c = ring[i + 1][f], d = ring[i + 1][e];
          m.st = con;
          uint32_t v = m.vert({a.x, hy[i], a.y}, nm(i), {dot(a, dir), hy[i] * 1.2f});
          m.vert({b.x, hy[i], b.y}, nm(i), {dot(b, dir), hy[i] * 1.2f});
          m.vert({c.x, hy[i + 1], c.y}, nm(i + 1), {dot(c, dir), hy[i + 1] * 1.2f});
          m.vert({d.x, hy[i + 1], d.y}, nm(i + 1), {dot(d, dir), hy[i + 1] * 1.2f});
          m.tri(v, v + 1, v + 2);
          m.tri(v, v + 2, v + 3);
        }
        float yt = y0 + H;
        auto q3 = [](vec2 p, float y) { return vec3{p.x, y, p.y}; };
        m.st = dk;
        m.quad(q3(lip[e], yt), q3(lip[f], yt), q3(out[f], yt), q3(out[e], yt));
        m.st = S(0x5a6a34, M_GRASS, .95f);
        m.quad(q3(out[e], yt), q3(out[f], yt), q3(foot[f], gy(foot[f].x, foot[f].y) - .25f), q3(foot[e], gy(foot[e].x, foot[e].y) - .25f));
        if (nr) {
          m.st = S(0xc8ccd0, M_METAL, .28f, 0, .95f);
          m.cyl(q3(lip[e], yt), q3(lip[f], yt), .035f, .035f, 8, false);
          m.st = S(0x3a6a8a, M_PAINT, .7f);
          vec2 l2 = mid(lip[e], in[e], .10f), l3 = mid(lip[f], in[f], .10f);
          m.quad(q3(l2, yt - .30f), q3(l3, yt - .30f), q3(mid(lip[f], in[f], .03f), yt - .10f), q3(mid(lip[e], in[e], .03f), yt - .10f));
        }
        if (!nr) continue;
        vec2 c = (in[e] + in[f]) * .5f;
        float hw = len(in[f] - in[e]) * .5f, yaw = atan2f(nn.y, nn.x), tn = tanf(PI / 8);
        vec3 o0{c.x, 0, c.y};
        k.solid(SOL_QUARTER, o0 + o * (D * .5f), {D * .5f, 0, hw + tn * D}, yaw, y0 - 1.5f, y0, yt, SF_CONCRETE);
        k.solid(SOL_BOX, o0 + o * (D + DK2), {DK2, 0, hw + tn * (D + 2 * DK2)}, yaw, y0 - 1.5f, yt, yt, SF_CONCRETE);
        k.rail({q3(lip[e], yt + .035f), q3(lip[f], yt + .035f)}, SF_METAL, "Saucer Coping");
        float gl = std::min(gy(foot[e].x, foot[e].y), gy(foot[f].x, foot[f].y)) - .25f;
        k.solid(SOL_WEDGE, o0 + o * (D + 2 * DK2 + 1.8f), {1.8f, 0, hw + tn * (D + 2 * DK2)}, yaw + PI, -1.5f, gl, yt, SF_GRASS);
      }
      solidP(in, -1, y0);
      float yt = y0 + H;
      if (nr) {
        ledge({cx - 3, y0, cz - .6f}, {cx + 3, y0 + .34f, cz + .6f}, "Saucer Island", 0x6a6a70);
        k.pipeRail({cx - 9.5f, y0 + .5f, cz + 2.6f}, {cx - 5, y0 + .5f, cz + 2.6f}, .035f, S(0xd8a02a, M_METAL, .4f), "Saucer Rail", 2.2f);
        m.st = S(0xf0c040, M_PAINT, .7f);
        hoop({cx + 7.5f, y0 + .01f, cz}, {1, 0, 0}, {0, 0, 1}, 1.6f, .05f, 24);
      }
      // ramped paths up to the rim at both ends
      for (float e : {-1.f, 1.f}) {
        float x = cx + e * (12 + D + 2 * DK2), L = 9, yb = gy(x + e * L, cz) - .02f;
        slope({x + e * L, yb, cz}, e < 0 ? 0 : PI, L, 3.2f, yt - yb, S(0x8a857c, M_STONE, .8f, 0, 1));
        for (float z : {-4.6f, 4.6f}) lantern({x - e * .6f, yt, cz + z});
        if (nr)
          for (float z : {-3.f, 3.f}) k.prop(PR_BENCH, {x - e * .5f, yt, cz + z}, e < 0 ? -PI / 2 : PI / 2);
      }
    }

    // ---- the mall's end: a stone terrace, two flights of steps, the angel's fountain below ----
    void terrace() {
      const float X0 = 524, X1 = 564, T = 4.7f, A = 2.5f, B = 1.45f;
      Finish st = S(0xb09a78, M_STONE, .8f, 0, .8f), pv = S(0xa06a50, M_PAVER, .8f), tr = S(0xb8a684, M_STONE, .7f, 0, 1), as = S(0x4a494c, M_ASPHALT, .9f);
      auto slab = [&](float x0, float x1, float z0, float z1, float y, Finish f) {
        paving(x0, x1, z0, z1, y, f);
        walls(rc(x0, x1, z0, z1), std::min(y, 0.f) - 1.4f, y - .002f, st);
        if (nr) k.solidBox({x0, -2, z0}, {x1, y, z1}, SF_CONCRETE);
      };
      slab(X0, X1, -1172, -1150, T, pv);
      slab(528, 560, -1192, -1172, A, pv);
      slab(528, 560, -1240, -1192, B, pv);
      paving(X0, X1, -1165.1f, -1156.9f, T + .01f, as);
      decal(m, {536, T + .012f, -1151.5f}, {16, 0, 0}, {0, 0, -5}, tTile);
      slope({544, 4.36f, -1132}, -PI / 2, 18, 11, T - 4.36f, S(0x8d857a, M_PAVER, .8f));
      slope({502, 1.3f, -1161}, 0, 22, 8.2f, T - 1.3f, as, SF_ASPHALT);
      slope({586, 2.26f, -1161}, PI, 22, 8.2f, T - 2.26f, as, SF_ASPHALT);
      for (float e : {-1.f, 1.f}) {
        float x = e < 0 ? X0 : X1;
        for (auto z : {vec2{-1150, -1156.7f}, vec2{-1165.3f, -1172}}) balustrade({x, T, z.x}, {x, T, z.y}, 1, tr, true, "Terrace Balustrade");
        balustrade({544 + e * 6, T, -1150}, {x, T, -1150}, 1, tr);
        balustrade({544 + e * 14.6f, T, -1172}, {x, T, -1172}, 1, tr, true, "Terrace Balustrade");
        for (float z : {-1156.4f, -1165.6f}) {
          box({x - .5f, T, z - .5f}, {x + .5f, T + 1.5f, z + .5f}, tr, SF_CONCRETE);
          m.st = tr;
          if (nr) m.ball({x, T + 1.85f, z}, {.38f, .38f, .38f}, 14, 9);
        }
        float px = 544 + e * 14.6f;
        box({px - .55f, A, -1172.4f}, {px + .55f, T + 1.7f, -1171.2f}, tr, SF_CONCRETE);
        decal(m, {px - .5f, T - 1.6f, -1172.42f}, {1, 0, 0}, {0, 1.6f, 0}, tTile);
        x = 544 + e * 16;
        for (auto z : {vec2{-1172, -1192}, vec2{-1192, -1240}}) {
          float y = z.x > -1180 ? A : B;
          balustrade({x, y, z.x - (y == A ? 0 : 1)}, {x, y, z.y}, .95f, tr, true, "Terrace Balustrade");
        }
      }
      stairs({544, A, -1176.81f}, PI / 2, 28, 13, (T - A) / 13, .37f, S(0xb4a68c, M_STONE, .7f, 0, 1), 1, 2);
      stairs({544, B, -1194.52f}, PI / 2, 24, 6, .175f, .42f, S(0xb4a68c, M_STONE, .7f, 0, 1), 1, 2);
      for (float e : {-1.f, 1.f}) {
        ledge({544 + e * 14 - .5f, A, -1188}, {544 + e * 14 + .5f, A + .45f, -1181}, "Terrace Bench", 0xa89878);
        ledge({544 + e * 14 - .5f, B, -1230}, {544 + e * 14 + .5f, B + .45f, -1222}, "Terrace Bench", 0xa89878);
        for (float z : {-1190.8f, -1238.5f}) lantern({544 + e * 15, z < -1200 ? B : A, z});
      }
      balustrade({535.4f, B, -1240}, {552.6f, B, -1240}, .95f, tr, true, "Terrace Balustrade");
      for (float x : {532.f, 556.f}) {
        float yb = gy(x, -1253) - .02f;
        slope({x, yb, -1253}, PI / 2, 13, 6, B - yb, S(0x8d857a, M_PAVER, .8f));
      }
      const vec3 f{544, B, -1217};
      auto bowl = [&](float y, float r, float h, float ft) {
        m.st = tr;
        lathe(m, f, {0, 1, 0},
              {{ft, y},
               {ft * 1.05f, y + h * .4f},
               {r * .75f, y + h * .7f},
               {r, y + h * .88f},
               {r, y + h * .88f},
               {r, y + h},
               {r, y + h},
               {r - .4f, y + h},
               {r - .4f, y + h},
               {r - .4f, y + h - .16f}},
              nr ? 44 : 14);
        m.st = S(0x2a5a5c, M_WATER, .05f, 0, .3f);
        m.cyl(f + vec3{0, y + h - .14f, 0}, f + vec3{0, y + h - .12f, 0}, r - .4f, r - .4f, nr ? 44 : 14);
      };
      bowl(0, 7.4f, .6f, 7.2f);
      bowl(.4f, 3.2f, 1.7f, 1.1f);
      bowl(2.0f, 1.7f, 1.1f, .6f);
      cyl(f + vec3{0, 3, 0}, .9f, .7f, .5f, 14, bronze());
      figure(f + vec3{0, 3.9f, 0}, -PI / 2, 1.5f, bronze(),
             {{0, .95f, 0},
              {.04f, 1.35f, 0},
              {.10f, 1.66f, .04f},
              {.40f, .86f, -.24f},
              {.12f, 1.05f, -.36f},
              {.46f, 1.10f, .28f},
              {.16f, 1.10f, .36f},
              {.10f, .52f, -.10f},
              {0, .05f, -.12f},
              {.02f, .50f, .13f},
              {-.20f, .10f, .14f}},
             true);
      for (float e : {-1.f, 1.f}) {
        m.st = bronze();
        for (int i = 0; i < 5; i++) {
          vec3 a = f + vec3{e * .2f, 5.9f, .2f}, t = f + vec3{e * (1.9f - i * .22f), 6.9f - i * .42f, .5f};
          m.quad(a, a + vec3{0, -.3f, 0}, t + vec3{0, -.5f, 0}, t);
        }
      }
      if (nr) {
        k.solid(SOL_CYL, f, {7.4f, 0, 7.4f}, 0, 0, B + .6f, B + .6f, SF_CONCRETE, true);
        k.solid(SOL_CYL, f, {3.2f, 0, 3.2f}, 0, 0, B + 2.1f, B + 2.1f, SF_CONCRETE);
        k.solid(SOL_CYL, f, {.8f, 0, .8f}, 0, 0, B + 5.6f, B + 5.6f, SF_CONCRETE);
        std::vector<vec3> r;
        for (int i = 0; i <= 30; i++) {
          float a = TAU * i / 30;
          r.push_back(f + vec3{cosf(a) * 7.35f, .61f, sinf(a) * 7.35f});
        }
        k.rail(r, SF_CONCRETE, "Angel Fountain");
        for (int i = 0; i < 6; i++) jet(f + vec3{cosf(TAU * i / 6) * 5, .5f, sinf(TAU * i / 6) * 5});
      }
    }

    // ---- the small landmarks ----
    void carousel() {
      const vec3 c{640, 3.5f, -1110};
      Finish br = S(0x9a4a34, M_BRICK, .9f), st = S(0xc8bca2, M_STONE, .8f, 0, 1);
      Poly o = ngon(c.x, c.z, 9.4f, 8, PI / 8);
      for (int i = 0; i < 8; i++) {
        vec2 a = o[i], b = o[(i + 1) & 7];
        m.st = st;
        m.quad({a.x, 1.5f, a.y}, {b.x, 1.5f, b.y}, {b.x, c.y, b.y}, {a.x, c.y, a.y});
        box({a.x - .55f, c.y, a.y - .55f}, {a.x + .55f, c.y + 4.6f, a.y + .55f}, br, SF_BRICK, false, 4);
        MB w = fr(a, b, c.y);
        float L = len(b - a);
        arched(w, 0, L, 3.4f, 4.6f, {L * .5f, L * .5f - .6f, 3.4f, 3.4f, 1}, .5f, br, st);
        w.st = S(i & 1 ? 0xf0e8d8 : 0xc8302a, M_CLOTH, .8f);
        w.quad({.5f, 4.05f, .3f}, {L - .5f, 4.05f, .3f}, {L - .5f, 4.5f, .3f}, {.5f, 4.5f, .3f});
      }
      lid(o, c.y, S(0xb8b0a0, M_STONE, .7f, 0, 1));
      solidP(o, 0, c.y);
      cornice(o, c.y + 4.4f, .5f, .4f, st, false);
      cone(ngon(c.x, c.z, 10, 8, PI / 8), c.y + 4.9f, c + vec3{0, 8.6f, 0}, S(0x5a6a60, M_ROOF));
      cyl(c + vec3{0, 8.4f, 0}, 1, .9f, .7f, 8, st);
      m.st = gold();
      m.ball(c + vec3{0, 9.9f, 0}, {.4f, .5f, .4f}, 8, 5);
      for (vec3 q : {vec3{0, 0, 9.2f}, vec3{0, 0, -9.2f}, vec3{-9.2f, 0, 0}, vec3{9.2f, 0, 0}}) {
        float yb = gy(c.x + q.x * 1.45f, c.z + q.z * 1.45f) - .02f;
        slope({c.x + q.x * 1.4f, yb, c.z + q.z * 1.4f}, atan2f(-q.z, -q.x), 4.6f, 3.4f, c.y - yb, st);
      }
      cyl(c, .22f, 6.6f, 6.6f, 32, S(0xa87a48, M_WOOD, .6f), SF_WOOD);
      cyl(c, 4.2f, 1.5f, 1.5f, 12, S(0xd8c890, M_PAINT, .4f), SF_WOOD);
      cyl(c + vec3{0, 3.7f, 0}, .5f, 6.4f, 6.6f, 24, S(0xc8302a, M_CARPAINT, .4f));
      if (!nr) return;
      static const unsigned hc[] = {0xf0ece0, 0x3a2418, 0x8a4a24, 0xd8d0c0, 0x24201c};
      for (int r2 = 0; r2 < 2; r2++)
        for (int i = 0; i < 9; i++) {
          float a = TAU * i / 9 + r2 * .35f, R = 3.4f + r2 * 2.1f;
          vec3 p = c + vec3{cosf(a) * R, .45f + .18f * sinf(i * 2.4f), sinf(a) * R};
          horse(p, a + PI / 2, .72f, S(hc[(i + r2 * 2) % 5], M_CARPAINT, .4f));
          MB w = k.mb();
          w.X = mAt(p, a + PI / 2);
          w.st = S(i & 1 ? 0xb8242a : 0x2a4aa8, M_CLOTH, .7f);
          w.box({-.05f, 1.17f, 0}, {.22f, .05f, .23f});
          m.st = gold();
          m.cyl(p + vec3{0, .3f, 0}, {p.x, c.y + 3.8f, p.z}, .03f, .03f, 6, false);
          k.solid(SOL_CYL, p, {.3f, 0, .3f}, 0, c.y, c.y + 1.5f, c.y + 1.5f, SF_WOOD, true);
        }
      for (int i = 0; i < 16; i++) {
        float a = TAU * i / 16;
        m.st = lit(i & 1 ? 0xffe2a0 : 0xff9a5a, .35f);
        m.ball(c + vec3{cosf(a) * 6.62f, 3.95f, sinf(a) * 6.62f}, {.09f, .09f, .09f}, 6, 4);
      }
    }
    void bandshell() {
      const vec3 c{510, 4.25f, -1082};
      Finish st = S(0xc4bca8, M_STONE, .75f, 0, 1);
      box({c.x - 9, 2, c.z - 6}, {c.x + 8, c.y + .9f, c.z + 6}, st, SF_CONCRETE);
      stairs({c.x + 11.8f, c.y - .70f, c.z}, PI, 9, 9, .178f, .42f, st, 0, 0);
      {
        MB w = k.mb();
        w.X = mAt({c.x + 4, c.y + .9f, c.z}, PI);
        w.st = S(0xd0c8b2, M_STONE, .8f, 0, 1);
        auto shell = [](float u, float v) {
          float a = PI * u, b = v * PI * .5f;
          return vec3{sinf(b) * 7, sinf(a) * cosf(b) * 7.2f, -cosf(a) * cosf(b) * 6};
        };
        patch(w, nr ? 24 : 8, nr ? 10 : 4, shell);
        if (nr)
          for (int j = 0; j < 24; j++) {
            vec3 a = shell(j / 24.f, 0), b = shell((j + 1) / 24.f, 0);
            w.st = st;
            w.quad(a + vec3{-.3f, 0, 0}, b + vec3{-.3f, 0, 0}, b * 1.09f + vec3{-.3f, 0, 0}, a * 1.09f + vec3{-.3f, 0, 0});
            w.quad(a + vec3{-.3f, 0, 0}, b + vec3{-.3f, 0, 0}, b + vec3{.3f, 0, 0}, a + vec3{.3f, 0, 0});
          }
      }
      if (nr) {
        k.solidBox({c.x - 4, c.y, c.z - 6.2f}, {c.x - 2.6f, c.y + 6, c.z + 6.2f}, SF_CONCRETE);
        k.rail({{c.x + 8, c.y + .9f, c.z - 6}, {c.x + 8, c.y + .9f, c.z + 6}}, SF_CONCRETE, "Bandshell Stage");
        for (int i = 0; i < 3; i++)
          for (float e : {-1.f, 1.f}) {
            vec2 q{c.x + 15 + i * 2.6f, c.z + e * 3.4f};
            k.prop(PR_BENCH, on(q.x, q.y), -PI / 2);
          }
      }
    }
    void obelisk() {
      const vec3 c{650, 3.5f, -1302};
      Finish st = S(0xb09a84, M_STONE, .7f, 0, .7f);
      for (int i = -1; i < 3; i++)
        box({c.x - 5.5f + i * 1.0f, 1.5f, c.z - 5.5f + i * 1.0f}, {c.x + 5.5f - i * 1.0f, c.y + i * .3f, c.z + 5.5f - i * 1.0f}, st, SF_CONCRETE);
      box({c.x - 1.6f, c.y + .6f, c.z - 1.6f}, {c.x + 1.6f, c.y + 2.6f, c.z + 1.6f}, st, SF_CONCRETE);
      m.st = st;
      auto fr4 = [&](float y0, float r0, float y1, float r1) {
        for (int i = 0; i < 4; i++) {
          float s[4][2] = {{-1, 1}, {1, 1}, {1, -1}, {-1, -1}};
          int j = (i + 1) & 3;
          m.quad({c.x + s[i][0] * r0, y0, c.z + s[i][1] * r0}, {c.x + s[j][0] * r0, y0, c.z + s[j][1] * r0}, {c.x + s[j][0] * r1, y1, c.z + s[j][1] * r1},
                 {c.x + s[i][0] * r1, y1, c.z + s[i][1] * r1});
        }
      };
      fr4(c.y + 2.9f, 1.15f, c.y + 21.5f, .78f);
      fr4(c.y + 21.5f, .78f, c.y + 23.4f, .02f);
      for (float x : {-.95f, .95f})
        for (float z : {-.95f, .95f}) {
          m.st = bronze();
          m.ball(c + vec3{x, 2.75f, z}, {.25f, .18f, .25f}, 8, 5);
        }
      if (nr) {
        k.solidBox({c.x - 1.1f, c.y, c.z - 1.1f}, {c.x + 1.1f, c.y + 22, c.z + 1.1f}, SF_CONCRETE);
        for (int e : {-1, 1}) k.rail({{c.x - 3.5f, c.y + .6f, c.z + e * 3.5f}, {c.x + 3.5f, c.y + .6f, c.z + e * 3.5f}}, SF_CONCRETE, "Obelisk Step");
      }
    }
    void folly() {  // a toy castle on the park's highest rock
      const float X = 458, Z = -1213, T = 5.75f;
      Finish st = S(0x8f8a7e, M_ROCK, .9f), s2 = S(0x9a9488, M_STONE, .85f, 0, .4f), pv = S(0x8a857a, M_PAVER, .8f);
      Poly b = {{X - 10, Z + 7}, {X + 10, Z + 7}, {X + 11, Z - 6}, {X + 3, Z - 10}, {X - 9, Z - 8}};
      walls(b, 2.4f, T, st);
      lid(b, T, pv);
      solidP(b, 0, T);
      stairs({X, 4.95f, Z + 8.4f}, -PI / 2, 5, 5, .16f, .3f, s2, 1, 0);
      auto cren = [&](const Poly &p, float y) {
        for (size_t i = 0; i < p.size(); i++) {
          vec2 a = p[i], e = p[(i + 1) % p.size()];
          float L = len(e - a);
          MB w = fr(a, e, y);
          w.st = s2;
          w.bbox({0, 0, -.35f}, {L, .55f, .1f}, 4);
          int n = std::max(2, (int)(L / 1.1f));
          if (nr)
            for (int j = 0; j < n; j++) w.bbox({(j + .2f) * L / n, .55f, -.35f}, {(j + .75f) * L / n, 1.05f, .1f}, 4);
        }
      };
      Poly h = rc(X - 8, X - 1, Z - 6, Z + 1);
      walls(h, T, T + 6.5f, s2);
      lid(h, T + 6.5f, roofing());
      solidP(h, T, T + 6.5f);
      cren(h, T + 6.5f);
      Poly t = ngon(X + 2.4f, Z - 3.4f, 2.9f, nr ? 14 : 7);
      walls(t, T, T + 14, s2);
      solidP(ngon(X + 2.4f, Z - 3.4f, 2.9f, 6), T, T + 14);
      cornice(t, T + 11.4f, .5f, .3f, s2, false);
      cren(t, T + 14);
      cone(ngon(X + 2.4f, Z - 3.4f, 2.0f, nr ? 12 : 6), T + 14, {X + 2.4f, T + 18.5f, Z - 3.4f}, S(0x5a6a60, M_ROOF));
      flag({X + 2.4f, T + 18, Z - 3.4f}, 3, tFlags[5], .4f, 1.6f);
      for (int i : {0, 1, 3}) {
        MB w = fr(h[i], h[(i + 1) & 3], T);
        for (float x : {1.8f, 5.2f}) {
          Arch a{x, .55f, i ? 1.2f : (x < 3 ? 0 : 1.2f), 2.2f, .9f, true};
          pane(w, a, .05f, dark());
          archTrim(w, a, .2f, .15f, s2);
          Arch a2{x, .5f, 4, 5, .7f, true};
          pane(w, a2, .05f, dark());
          archTrim(w, a2, .18f, .15f, s2);
        }
      }
      if (nr) {
        for (int i = 0; i < 5; i++) {
          vec2 a = b[i], e = b[(i + 1) % 5];
          if (!i) {
            for (float s : {-1.f, 1.f}) box({X + s * 6.5f - 3.4f, T, Z + 6.6f}, {X + s * 6.5f + 3.4f, T + .9f, Z + 7}, s2, SF_CONCRETE, true);
            continue;
          }
          vec2 d = norm(e - a);
          float L = len(e - a);
          MB w = fr(a, e, T);
          w.st = s2;
          w.bbox({0, 0, -.4f}, {L, .9f, 0}, 4);
          vec2 c = (a + e) * .5f;
          k.solid(SOL_BOX, {c.x + d.y * .2f, 0, c.y - d.x * .2f}, {L * .5f, 0, .2f}, atan2f(d.y, d.x), T, T + .9f, T + .9f, SF_CONCRETE, true);
        }
        bed({X + 6, T, Z - 2}, {X + 8.6f, T + .45f, Z + 3}, "Castle Planter", 5);
      }
    }
    void zoo() {  // brick quadrangle by the avenue: gate, clock tower, pool with sea lions
      const float x0 = 742, x1 = 777, z0 = -1139, z1 = -1091, T = 1.5f;
      Finish br = S(0x8f4a34, M_BRICK, .9f), st = S(0xc4b89e, M_STONE, .8f, 0, 1), rf = S(0x4a5a58, M_ROOF);
      Poly p = rc(x0, x1, z0, z1);
      walls(p, -1, T, st);
      lid(p, T, S(0x9a6a54, M_PAVER, .8f));
      solidP(p, -1, T);
      auto shed = [&](float a, float b, float c, float d, float h) {
        Poly q = rc(a, b, c, d);
        walls(q, T, T + h, br);
        solidP(q, 0, T + h);
        hip(a - .4f, b + .4f, c - .4f, d + .4f, T + h, T + h + 2.6f, std::min(b - a, d - c) * .5f, rf);
        if (nr) course(q, T + h - .5f, .5f, .2f, st);
        for (int i = 0; i < 4; i++) {
          MB w = fr(q[i], q[(i + 1) & 3], T);
          float L = len(q[(i + 1) & 3] - q[i]);
          int n = std::max(1, (int)(L / 4));
          for (int j = 0; j < n; j++) {
            Arch g{L * (j + .5f) / n, .9f, .9f, 2.3f, .9f};
            pane(w, g, .05f, curtain(0x4a3a28, 1), nullptr, j * 9.f);
            if (nr) archTrim(w, g, .22f, .12f, st);
          }
        }
      };
      shed(745, 774, -1138, -1130, 4.2f);
      shed(745, 757, -1100, -1092, 4.2f);
      shed(761, 774, -1100, -1092, 4.2f);
      stairs({781.6f - 1.2f, C, -1115}, PI, 9, 8, .17f, .42f, st, 1, 1);
      {
        float yb = gy(733, -1115) - .02f;
        slope({733, yb, -1115}, 0, 9, 4.6f, T - yb, S(0x8a857c, M_STONE, .8f, 0, 1));
      }
      for (float x : {742.4f, 776.6f}) {
        for (float z : {-1119.6f, -1110.4f}) {
          box({x - .7f, T, z - .7f}, {x + .7f, T + 4.4f, z + .7f}, br, SF_BRICK);
          box({x - .9f, T + 4.4f, z - .9f}, {x + .9f, T + 4.8f, z + .9f}, st);
          if (nr) bird({x, T + 4.8f, z}, x > 760 ? 0 : PI, true, 0x4a5a4c);
        }
        box({x - .25f, T + 3.4f, -1119}, {x + .25f, T + 4.5f, -1111}, iron());
        for (float e : {-.3f, .3f}) {
          MB w = e > 0 ? fr({x + e, -1111.5f}, {x + e, -1118.5f}, T + 3.25f) : fr({x + e, -1118.5f}, {x + e, -1111.5f}, T + 3.25f);
          decal(w, {0, 0, 0}, {7, 0, 0}, {0, 1.45f, 0}, tZoo, .05f);
        }
        for (auto z : {vec2{-1130, -1120.3f}, vec2{-1109.7f, -1100}}) railings({x, T, z.x}, {x, T, z.y}, 2.2f, iron());
      }
      box({757.5f, T, -1099}, {760.7f, T + 8, -1095.6f}, br, SF_BRICK);
      cone(rc(757.1f, 761.1f, -1099.4f, -1095.2f), T + 8, {759.1f, T + 11, -1097.3f}, rf);
      {
        MB w = fr({760.7f, -1099}, {757.5f, -1099}, T);
        decal(w, {.4f, 5.2f, .05f}, {2.4f, 0, 0}, {0, 2.4f, 0}, tClock, .05f);
        w.st = bronze();
        if (nr)
          for (int i = 0; i < 5; i++) w.cyl({.6f + i * .5f, 4.0f, .3f}, {.6f + i * .5f, 4.4f, .3f}, .2f, .08f, 8);
      }
      const vec3 c{759, T, -1115};
      cyl(c, .5f, 6, 6, 32, granite(0x8a857c), SF_CONCRETE);
      m.st = S(0x2a6a70, M_WATER, .05f, 0, .3f);
      m.cyl(c + vec3{0, .5f, 0}, c + vec3{0, .52f, 0}, 5.5f, 5.5f, nr ? 32 : 10);
      m.st = S(0x7a766e, M_ROCK, .9f);
      m.roundBox(c + vec3{0, .5f, 0}, {1.6f, .6f, 1.2f}, .4f);
      m.roundBox(c + vec3{.4f, 1.2f, .1f}, {.9f, .5f, .8f}, .3f);
      if (!nr) return;
      for (int i = 0; i < 4; i++) {
        static const vec3 q[] = {{.4f, 1.68f, 0}, {-1.1f, 1.1f, .3f}, {3, .48f, 1.6f}, {-2.6f, .48f, -2.4f}};
        MB w = k.mb();
        w.X = mAt(c + q[i], i * 1.7f);
        w.st = S(0x2f2622, M_CARPAINT, .25f);
        w.ball({-.35f, .16f, 0}, {.62f, .19f, .22f}, 10, 6);
        w.cyl({.05f, .18f, 0}, {.32f, .62f, 0}, .19f, .12f, 8, false);
        w.ball({.38f, .70f, 0}, {.17f, .11f, .11f}, 8, 5);
        for (float e : {-1.f, 1.f}) w.quad({.05f, .06f, e * .15f}, {.3f, .02f, e * .2f}, {.2f, .02f, e * .55f}, {-.05f, .03f, e * .5f});
      }
      std::vector<vec3> r;
      for (int i = 0; i <= 24; i++) {
        float a = TAU * i / 24;
        r.push_back(c + vec3{cosf(a) * 5.95f, .51f, sinf(a) * 5.95f});
      }
      k.rail(r, SF_CONCRETE, "Sea Lion Pool");
      for (float x : {749.f, 769.f})
        for (float z : {-1127.f, -1103.5f}) bed({x - 2, T, z - .9f}, {x + 2, T + .45f, z + .9f}, "Zoo Planter", (int)(x + z), .4f);
      for (float x : {747.f, 771.f}) lantern({x, T, -1115 + (x < 760 ? 5.5f : -5.5f)});
    }
    void plaza(vec3 c, float R, vec3 foot, float yaw) {
      Finish f = S(0xa8a094, M_STONE, .7f, 0, 1);
      cyl({c.x, -.6f, c.z}, .6f + c.y, R, R, 40, f, SF_CONCRETE);
      cyl({c.x, -.6f, c.z}, .6f + (c.y + C) * .5f, R + 1.6f, R + 1.6f, 40, f, SF_CONCRETE);
      slope(foot, yaw, len(vec2{c.x - foot.x, c.z - foot.z}) - R + .1f, 5, c.y - foot.y, f);
    }                 // a round stone platform with one step and a ramp from the corner
    void corners() {  // what stands at the park's two southern corners
      if (in(287, -936)) {
        const float y = .92f;
        vec3 c{287, y, -936};
        plaza(c, 8.5f, {278.5f, C, -927.5f}, -PI / 4);
        box(c + vec3{-3, 0, -2}, c + vec3{3, 1.2f, 2}, granite(0xb0a898), SF_CONCRETE);
        box(c + vec3{-1.7f, 1.2f, -1.4f}, c + vec3{1.7f, 12.5f, 1.4f}, S(0xc0b8a4, M_STONE, .7f, 0, .7f), SF_CONCRETE);
        box(c + vec3{-2.1f, 12.5f, -1.8f}, c + vec3{2.1f, 13.3f, 1.8f}, S(0xc8c0ac, M_STONE, .7f, 0, 1));
        for (float e : {-1.f, 1.f}) {
          horse(c + vec3{e * .9f, 13.3f, 0}, 2.3f, 1.05f, gold());
          figure(c + vec3{e * 2.3f, 1.2f, 1.2f}, 2.2f, 1.25f, S(0xb8b0a0, M_STONE, .8f), seated(), true);
        }
        figure(c + vec3{0, 13.3f, .5f}, 2.3f, 1.7f, gold(),
               {{0, .95f, 0},
                {.04f, 1.36f, 0},
                {.08f, 1.70f, 0},
                {.30f, 1.05f, -.40f},
                {.05f, 1.15f, -.36f},
                {.30f, 1.95f, .34f},
                {.10f, 1.60f, .42f},
                {.06f, .5f, -.1f},
                {0, .05f, -.12f},
                {.1f, .5f, .13f},
                {.02f, .05f, .16f}},
               true);
        if (nr) {
          for (float e : {-1.f, 1.f}) k.rail({c + vec3{-3, 1.21f, e * 2}, c + vec3{3, 1.21f, e * 2}}, SF_CONCRETE, "Merchants Ledge");
        }
      }
      if (in(768, -937)) {
        const float y = .80f;
        vec3 c{768, y, -937};
        plaza(c, 10, {777.6f, C, -927.4f}, -PI * .75f);
        {
          float yb = gy(750.4f, -938.6f) - .02f;
          slope({750.4f, yb, -938.6f}, 0, 7.9f, 3.4f, y - yb, S(0xa8a094, M_STONE, .7f, 0, 1));
        }
        box(c + vec3{-1.5f, 0, -3}, c + vec3{1.5f, .6f, 3}, granite(0x8a5a4a), SF_CONCRETE);
        box(c + vec3{-1.1f, .6f, -2.5f}, c + vec3{1.1f, 3.4f, 2.5f}, granite(0x8a5a4a), SF_CONCRETE);
        horse(c + vec3{0, 3.4f, -.3f}, PI / 2, 1.55f, gold());
        figure(c + vec3{0, 3.4f + 1.62f * 1.55f - .7f, -.3f}, PI / 2, 1.5f, gold(),
               {{0, .50f, 0},
                {.02f, .95f, 0},
                {.06f, 1.28f, 0},
                {.36f, .72f, -.16f},
                {.08f, .75f, -.32f},
                {.28f, .70f, .22f},
                {.05f, .75f, .34f},
                {.24f, .36f, -.28f},
                {.12f, -.05f, -.30f},
                {.24f, .36f, .28f},
                {.12f, -.05f, .30f}});
        figure(c + vec3{.3f, 3.4f, 2}, PI / 2, 1.4f, gold(),
               {{0, .95f, 0},
                {.06f, 1.36f, 0},
                {.12f, 1.70f, 0},
                {.50f, 1.75f, .30f},
                {.24f, 1.45f, .30f},
                {.30f, 1.0f, -.4f},
                {.04f, 1.1f, -.36f},
                {.24f, .55f, -.1f},
                {.30f, .05f, -.12f},
                {-.02f, .5f, .13f},
                {-.3f, .1f, .16f}},
               true);
        if (nr) {
          for (float e : {-1.5f, 1.5f}) k.rail({c + vec3{e, .61f, -3}, c + vec3{e, .61f, 3}}, SF_CONCRETE, "General's Ledge");
          for (int i = 0; i < 6; i++) {
            float a = TAU * i / 6 + .5f;
            vec3 q = c + vec3{cosf(a) * 9, 0, sinf(a) * 9};
            lantern(q);
            if (i && i != 2) k.prop(PR_BENCH, c + vec3{cosf(a + .5f) * 9, 0, sinf(a + .5f) * 9}, a + .5f + PI / 2);
          }
        }
      }
    }
    void ballfield() {  // dirt diamond with chalk lines and a wire backstop
      const vec2 h{430, -1272};
      auto P = [&](float a, float r) {
        vec2 q = h + vec2{cosf(a), sinf(a)} * r;
        return on(q.x, q.y, .03f);
      };
      m.st = S(0xa0784e, M_ROOF, .95f);
      const float a0 = -PI * .75f, a1 = -PI * .25f;
      const int n = nr ? 16 : 6, rr = nr ? 8 : 2;
      for (int i = 0; i < n; i++)
        for (int j = 0; j < rr; j++) {
          float a = lerp(a0, a1, (float)i / n), b = lerp(a0, a1, (i + 1.f) / n), r0 = 24.f * j / rr, r1 = 24.f * (j + 1) / rr;
          m.quad(P(a, r0), P(b, r0), P(b, r1), P(a, r1));
        }
      if (!nr) return;
      m.st = S(0xe8e4d8, M_PAINT, .9f);
      for (float a : {a0, a1})
        for (int j = 0; j < 14; j++) {
          vec3 p = P(a, j * 2.f), q = P(a, j * 2 + 2.f), s = norm(cross(q - p, vec3{0, 1, 0})) * .06f, u{0, .012f, 0};
          m.quad(p - s + u, q - s + u, q + s + u, p + s + u);
        }
      m.st = S(0xf4f2ea, M_PLAIN, .7f);
      for (vec2 q : {vec2{0, 0}, vec2{a0, 18}, vec2{a1, 18}, vec2{-PI / 2, 25.4f}}) m.box(P(q.x, q.y) + vec3{0, .03f, 0}, {.22f, .04f, .22f});
      for (int i = 0; i < 5; i++) {
        float a = PI / 2 + (i - 2.5f) * .42f, b = a + .42f;
        vec3 p = P(a, 7), q = P(b, 7), u{0, 4.6f, 0};
        m.st = iron();
        m.cyl(p, p + u, .05f, .05f, 6);
        m.st = S(0x9aa0a0, M_FENCE);
        m.quadUV(p, q, q + u, p + u, {0, 0, len(q - p), 4.6f});
        k.solid(SOL_BOX, (p + q) * .5f, {len(q - p) * .5f, 0, .05f}, atan2f(q.z - p.z, q.x - p.x), p.y - .4f, p.y + 4.6f, p.y + 4.6f, SF_METAL, true);
      }
      for (float e : {-1.f, 1.f})
        for (int i = 0; i < 3; i++) {
          vec3 c = on(h.x + e * 13, h.y + 7);
          box({c.x - 4, c.y + i * .42f, c.z + i * .7f}, {c.x + 4, c.y + .42f + i * .42f, c.z + .55f + i * .7f}, S(0x9aa4a8, M_METAL, .5f, 0, .4f), SF_METAL,
              true);
          k.rail({{c.x - 4, c.y + .42f + i * .42f, c.z + i * .7f}, {c.x + 4, c.y + .42f + i * .42f, c.z + i * .7f}}, SF_METAL, "Bleachers");
        }
    }

    // ---- the edge: roads, sidewalk, boundary wall, and what faces the park across the avenues ----
    void border() {
      float x0 = cell.x, x1 = cell.y, z0 = cell.z, z1 = cell.w;
      const bool W0 = x0 < 270, E0 = x1 > 785, S0 = z1 > -915;
      Finish hex = S(0x8f897e, M_PAVER, .85f), kerb = S(0xa09a92, M_STONE, .8f, 0, 1);
      auto walk = [&](float a, float b, float c, float d) {
        box({a, 0, c}, {b, C, d}, kerb, SF_CONCRETE, false, 12);
        paving(a, b, c, d, C, hex);
      };
      const float zb = std::min(z1, -1098.f);
      if (W0) {
        k.roads(264, 272, z0, z1);
        if (zb > z0) {
          k.roads(256, 264, z0, zb);
          walk(251, 256, z0, zb);
        }
      }
      if (E0) {
        k.roads(784, 792, z0, z1);
        if (zb > z0) {
          k.roads(792, 800, z0, zb);
          walk(800, 805, z0, zb);
        }
      }
      if (S0) {
        k.roads(x0, x1, -921, -912);
        walk(std::max(x0, 272.f), std::min(x1, 784.f), -926, -921);
      }
      float zs = S0 ? -926 : z1;
      if (W0) walk(272, 277, z0, zs);
      if (E0) walk(779, 784, z0, zs);
      auto gate = [&](float x, float z) {
        for (float d = -3; d <= 3; d++)
          if (raster().at(x + (z > -930 ? d : 0), z + (z > -930 ? 0 : d)) & (ROAD | PATH)) return true;
        return false;
      };  // keep the mouths of drives and paths clear
      if (nr) {
        for (float z = floorf(z0 / 13) * 13; z < zs; z += 13) {
          if (z < z0 || z < -1400) continue;
          if (W0) {
            if (!gate(278, z)) k.prop(PR_LAMP, {272.6f, C, z}, PI);
            if (!gate(278, z + 6.5f)) k.prop(PR_TREE_A + ((int)z & 1), {273.4f, C, z + 6.5f}, z);
            if (wallAt(false, 277, z + 3)) k.prop(PR_BENCH, {276.1f, C, z + 3}, PI / 2 + PI);
          }
          if (E0) {
            if (!gate(778, z)) k.prop(PR_LAMP, {783.4f, C, z}, 0);
            if (!gate(778, z + 6.5f)) k.prop(PR_TREE_A + ((int)z & 1), {782.6f, C, z + 6.5f}, z);
            if (wallAt(false, 779, z + 3)) k.prop(PR_BENCH, {779.9f, C, z + 3}, -PI / 2 + PI);
          }
        }
        if (S0)
          for (float x = ceilf(x0 / 13) * 13; x < x1; x += 13) {
            if (x < 280 || x > 776) continue;
            if (!gate(x, -927)) k.prop(PR_LAMP, {x, C, -921.6f}, PI / 2);
            if (!gate(x + 6.5f, -927)) k.prop(PR_TREE_A + ((int)x & 1), {x + 6.5f, C, -922.4f}, x);
            if (wallAt(true, x + 3, -926)) k.prop(PR_BENCH, {x + 3, C, -925.1f}, PI);
            if ((int)x % 39 == 0) k.prop(PR_TRASH, {x + 5, C, -921.8f});
          }
      }
      const float seg = 6.35f;
      Finish st = S(0x8a8074, M_STONE, .9f, 0, .5f), cp = S(0xa89e90, M_STONE, .8f, 0, 1);
      auto wl = [&](bool ew, float f, float a, float b) {
        bool any = false;
        float s0 = a;
        for (float t = a; t < b - .01f; t += seg) {
          float e = std::min(b, t + seg);
          bool w = wallAt(ew, ew ? (t + e) * .5f : f, ew ? f : (t + e) * .5f);
          if (w && !any) s0 = t;
          if ((!w || e >= b - .01f) && (any || w)) {
            float s1 = w ? e : t;
            if (s1 - s0 > .5f) {
              vec3 lo = ew ? vec3{s0, -.4f, f - .3f} : vec3{f - .3f, -.4f, s0}, hi = ew ? vec3{s1, 1.05f, f + .3f} : vec3{f + .3f, 1.05f, s1};
              box(lo, hi, st, -1, false, 12);
              box({lo.x - (ew ? 0 : .06f), 1.05f, lo.z - (ew ? .06f : 0)}, {hi.x + (ew ? 0 : .06f), 1.18f, hi.z + (ew ? .06f : 0)}, cp, -1, false, 4);
              if (nr) {
                k.solidBox(lo, {hi.x, 1.18f, hi.z}, SF_CONCRETE, true);
                if (ew)
                  k.rail({{s0, 1.18f, f + (f > -900 ? 0 : .3f)}, {s1, 1.18f, f + .3f}}, SF_CONCRETE, "Park Wall");
                else {
                  float q = f < 500 ? f - .3f : f + .3f;
                  k.rail({{q, 1.18f, s0}, {q, 1.18f, s1}}, SF_CONCRETE, "Park Wall");
                }
                for (float e2 : {s0, s1}) {
                  vec3 q = ew ? vec3{e2, 0, f} : vec3{f, 0, e2};
                  if (fabsf(e2 - a) > .1f && fabsf(e2 - b) > .1f) {
                    box(q - vec3{.45f, .4f, .45f}, q + vec3{.45f, 1.55f, .45f}, cp, SF_CONCRETE, true);
                  }
                }
              }
            }
          }
          any = w;
        }
      };
      if (S0) wl(true, -926, std::max(x0, 277.f), std::min(x1, 779.f));
      if (W0) wl(false, 277, std::max(z0, -1406.f), zs);
      if (E0) wl(false, 779, std::max(z0, -1406.f), zs);
      // apartment houses facing the park beyond the last city block, plain backs behind them
      struct Lot {
        float a, b, h;
        unsigned c;
        int style;
        float set;
      };
      static const Lot wst[] = {{-1134, -1099, 52, 0xb8a484, 1, 0},
                                {-1210, -1146, 62, 0xb0a288, 1, -1},
                                {-1286, -1222, 58, 0x8a5a44, 7, 0},
                                {-1362, -1298, 70, 0xb8a68a, 1, -1},
                                {-1440, -1374, 54, 0x9a7a5c, 1, 44}},
                       est[] = {{-1134, -1099, 46, 0xc4b89e, 1, 0},
                                {-1210, -1146, 26, 0xc8c0ac, 1, 0},
                                {-1286, -1222, 60, 0xbcae90, 1, 48},
                                {-1362, -1298, 52, 0xa8947a, 2, 0},
                                {-1440, -1374, 66, 0xc0b498, 1, 54}};
      for (int e = 0; e < 2; e++)
        if (e ? E0 : W0)
          for (int i = 0; i < 5; i++) {
            const Lot &l = e ? est[i] : wst[i];
            float zc = std::max((l.a + l.b) * .5f, -1405.f);
            if (!in(e ? 790.f : 266.f, zc)) continue;
            float a = e ? 805 : 204, b = e ? 852 : 251;
            plain(a, b, l.a, l.b, l.h, l.c, l.style, 0xc8bca2, 200 + i * 3 + e, 0, std::max(0.f, l.set), 6);
            if (l.set < 0)
              for (float z : {l.a + 11, l.b - 11}) {
                Poly t = rc(b - 22, b - 4, z - 8, z + 8);
                float y = C + 5.1f + roundf((l.h - 5.1f) / 3.4f) * 3.4f;
                tower({{t, y + 30.6f}, {rc(b - 20, b - 6, z - 6, z + 6), y + 40.8f}}, y, face(l.c, 1), lime(), i * 5 + 3);
                Poly c = ngon(b - 13, z, 3.6f, 8, PI / 8);
                prism(c, y + 40.8f, y + 47, lime(), 0, -1, false);
                cone(ngon(b - 13, z, 4.2f, 8, PI / 8), y + 47, {b - 13, y + 54, z}, verdigris());
              }
            box({e ? 880.f : 120.f, 0, l.a - 14}, {e ? 930.f : 170.f, 34.f + 9 * ((i * 7 + e) % 5), l.b + 4}, S(0x8a7a68, M_FACADE, .9f, 0, (i % 3) / 8.f));
            k.roads(e ? 805 : 170, e ? 880 : 251, l.a - 12, l.a);
          }
      if (z0 < -1400) north(x0, x1);
    }
    static bool wallAt(bool ew, float x, float z) {
      auto r = [](float v, float a, float b) { return v > a && v < b; };
      if (ew) return !(r(x, 270, 306) || r(x, 432, 448) || r(x, 607, 625) || r(x, 742, 790));
      if (x < 500) return !(r(z, -948, -900) || r(z, -983, -967) || r(z, -1197, -1183) || r(z, -1237, -1227));
      return !(r(z, -985, -900) || r(z, -1121, -1109) || r(z, -1167, -1153));
    }
    void north(float x0, float x1) {  // green hoarding across the park where the map ends, and more park behind it
      const float z = -1407;
      float a = x0 < 270 ? 251 : x0, b = x1 > 785 ? 805 : x1;
      MB w = fr({a, z}, {b, z}, 0);
      int n = (int)((b - a) / 2.44f);
      for (int i = 0; i < n; i++) {
        float u = (b - a) * i / n, v = (b - a) * (i + 1) / n, y0 = std::min(gy(a + u, z), gy(a + v, z)) - .3f, y1 = std::max(gy(a + u, z), gy(a + v, z)) + 2.5f;
        w.st = S(rgb(0x24503c) * (i & 1 ? 1.f : .93f), M_PLY, .8f);
        w.quad({u, y0, 0}, {v, y0, 0}, {v, y1, 0}, {u, y1, 0});
        if (nr && i % 9 == 4) decal(w, {u + .2f, y1 - 1.5f, .04f}, {2.1f, 0, 0}, {0, .64f, 0}, tClosed);
        if (nr && i % 9 == 6) decal(w, {u + .3f, y1 - 2.0f, .04f}, {1.4f, 0, 0}, {0, 1.4f, 0}, tPost[(i / 9) % 3]);
      }
      if (nr) k.solidBox({a, -1, z - .3f}, {b, 9, z}, SF_WOOD);
      m.st = S(0x5a6a34, M_GRASS, .95f);
      const int N = 5;
      for (int i = 0; i < N; i++)
        for (int j = 0; j < 4; j++) {
          float u0 = std::max(277.f, lerp(x0, x1, (float)i / N)), u1 = std::min(779.f, lerp(x0, x1, (i + 1.f) / N)), v0 = -1420 - j * 45.f, v1 = v0 - 45;
          m.quad({u0, terrainY(u0 + .1f, v0) - .1f, v0}, {u1, terrainY(u1 - .1f, v0) - .1f, v0}, {u1, terrainY(u1 - .1f, v1), v1},
                 {u0, terrainY(u0 + .1f, v1), v1});
        }
      Rng r((unsigned)x0);
      for (int i = 0; i < (nr ? 60 : 34); i++) {
        float x = r.r(std::max(280.f, x0), std::min(776.f, x1)), zz = -1414 - r.f() * r.f() * 150, h = r.r(9, 15);
        unsigned lc = autumn(r, x, zz);
        if (nr && zz > -1450) {
          bigTree(x, zz, h, lc, i * 7, 0);
          continue;
        }
        m.crown({x, terrainY(x, zz) + h * .55f, zz}, {h * .32f, h * .45f, h * .32f}, rgb(lc) * .9f, x);
      }
      for (float e : {0.f, 1.f})
        if (e ? x1 > 785 : x0 < 270) k.roads(e ? 784 : 256, e ? 800 : 272, -1600, -1420);
    }

    void park(vec4 c) {
      cell = c;
      ground();
      strips();
      border();
      woods();
      int n = 0;
      for (vec4 q : rocks()) {
        n++;
        if (in(q.x, q.y)) outcrop(q, n * 17);
      }
      if (in(506, -958)) {
        launchRock();
        outcrop({507, -966.2f, 4.2f, 1.7f}, 71);
        outcrop({511, -953.4f, 2.0f, 1.2f}, 73);
      }
      if (in(676, -1032)) bridge();
      if (in(620, -1010)) shore();
      if (in(532, -1005)) saucer();
      if (in(544, -1172)) terrace();
      if (in(640, -1110)) carousel();
      if (in(510, -1082)) bandshell();
      if (in(650, -1302)) obelisk();
      if (in(458, -1213)) folly();
      if (in(759, -1115)) zoo();
      if (in(430, -1272)) ballfield();
      corners();
      if (in(334, -1216)) {
        const float y = gy(334, -1216) + .30f;
        vec3 o{334, y, -1216};
        cyl({334, y - 1.6f, -1216}, 1.6f, 5.2f, 5.2f, 32, S(0x8a857c, M_STONE, .7f, 0, 1), SF_CONCRETE);
        decal(m, o + vec3{-3, .012f, 3}, {6, 0, 0}, {0, 0, -6}, tMosaic);
        if (nr)
          for (int i = 0; i < 5; i++) {
            float a = TAU * i / 5 + .3f;
            k.prop(PR_BENCH, o + vec3{cosf(a) * 4.5f, 0, sinf(a) * 4.5f}, a + PI / 2);
          }
      }
      if (nr) {
        static const vec2 mb[] = {{301, -929.5f}, {620.4f, -929}, {444.6f, -929}, {771, -967}, {281, -1184.4f}, {773, -1154.6f}};
        for (vec2 q : mb)
          if (in(q.x, q.y)) {
            vec3 p = on(q.x + 3, q.y);
            MB w = fr({q.x, q.y}, {q.x + 4, q.y}, gy(q.x, q.y));
            w.st = S(0x2f4034, M_METAL, .5f);
            for (float x : {.1f, 3.3f}) w.cyl({x, 0, -.06f}, {x, 2.7f, -.06f}, .06f, .06f, 8);
            w.bbox({0, .8f, -.12f}, {3.4f, 2.7f, -.02f});
            decal(w, {.1f, .85f, 0}, {3.2f, 0, 0}, {0, 1.8f, 0}, tLobby);
            k.solid(SOL_BOX, p - vec3{1.3f, 0, .06f}, {1.7f, 0, .1f}, 0, p.y - .5f, p.y + 2.7f, p.y + 2.7f, SF_METAL, true);
          }  // map boards at the gates
        if (in(395, -1080))
          for (int i = 0; i < 9; i++) {
            Rng r(i + 60);
            float x = 372 + r.r(-22, 34), z = -1088 + r.r(-20, 22);
            vec3 n = terrainN(x, z), u = norm(cross(n, vec3{sinf(i * 1.f), 0, .8f})), w = cross(u, n), p = on(x, z, .03f);
            static const unsigned bc[] = {0xb8342a, 0x2a5a8a, 0xe0b63e, 0x3a7a5a, 0xe8e0cc};
            m.st = S(bc[i % 5], M_CLOTH, .9f);
            m.quad(p - u * 1.1f - w * .8f, p + u * 1.1f - w * .8f, p + u * 1.1f + w * .8f, p - u * 1.1f + w * .8f);
            m.st = S(0x9a7044, M_WOOD, .9f);
            m.roundBox(p + u * .6f + vec3{0, .15f, 0}, {.22f, .15f, .16f}, .04f);
          }
      }
    }
    static int surface(float x, float z) {
      int f = raster().at(x, z);
      return f & ROAD ? SF_ASPHALT : f & PATH ? SF_CONCRETE : SF_GRASS;
    }
    bool block(const Block &b) {
      switch (b.special) {
        case BK_ROCK:
          rock(b);
          break;
        case BK_PATRICK:
          patrick(b);
          break;
        case BK_MOMA:
          moma(b);
          break;
        case BK_CENTRAL:
          terminal(b);
          break;
        case BK_HELMSLEY:
          gate(b);
          break;
        case BK_CHRYSLER:
          crown(b);
          break;
        case BK_CITICORP:
          slant(b);
          break;
        case BK_LEVER:
          lever(b);
          break;
        case BK_PLAZA:
          hotel(b);
          break;
        case BK_CARNEGIE:
          hall(b);
          break;
        case BK_CIRCLE:
          circle(b);
          break;
        default:
          return false;
      }
      return true;
    }
  };
  void paintEast() { East::paint(); }
  bool eastNear(const Block &b) { return East(*this, true).block(b); }
  bool eastFar(const Block &b) { return East(*this, false).block(b); }
  void parkNear(float x0, float x1, float z0, float z1) { East(*this, true).park({x0, x1, z0, z1}); }
  void parkFar(float x0, float x1, float z0, float z1) { East(*this, false).park({x0, x1, z0, z1}); }
  static int parkSurf(float x, float z) {
    return East::surface(x, z);
  }  // what the park is paved with at a point: roads asphalt, paths concrete, the rest grass
  // Rolling ground as a grid of the given step.
  void hills(float x0, float x1, float z0, float z1, float step) {
    MB m = mb();
    m.st = S(0x5a6a34, M_GRASS, .95f);
    int nx = (int)ceilf((x1 - x0) / step), nz = (int)ceilf((z1 - z0) / step);
    std::vector<uint32_t> id;
    for (int j = 0; j <= nz; j++)
      for (int i = 0; i <= nx; i++) {
        float x = lerp(x0, x1, (float)i / nx), z = lerp(z0, z1, (float)j / nz);
        id.push_back(m.vert({x, terrainY(x, z), z}, terrainN(x, z), {x, z}));
      }
    for (int j = 0; j < nz; j++)
      for (int i = 0; i < nx; i++) {
        uint32_t a = id[j * (nx + 1) + i], b = a + 1, c = a + nx + 1;
        m.tri(a, c, c + 1);
        m.tri(a, c + 1, b);
      }
  }
  bool specialNear(const Block &b) {
    if (b.special == BK_SKATE) {
      if (b.n == 46) {
        ground_();
        plaza();
        park();
        street();
        city();
      }
      return true;
    }
    return b.special != BK_CITY && (westNear(b) || eastNear(b));
  }
  bool specialFar(const Block &b) { return b.special != BK_CITY && (westFar(b) || eastFar(b)); }
