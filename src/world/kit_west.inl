  // ---- landmarks and the park ----------------------------------------------
  // Return true when a block is one of ours, false to leave it to the ordinary city builder.
  // ---- the west side: Times Square and its theatres, Herald Square, the arena, the post office, the bus terminal, the Empire State, Bryant Park and the
  // library, the convention center ---- Every builder makes the near and the far version from the same numbers, so the swap between them cannot be seen; `nr`
  // adds solids, ledges, props and relief.
  struct WWall {
    vec3 o, r, n;
    float w;
  };  // a straight wall seen from outside: lower left corner at the pavement, direction along it, outward normal, length
  static Poly wRect(float x0, float x1, float z0, float z1) { return {{x0, z0}, {x1, z0}, {x1, z1}, {x0, z1}}; }
  static Poly wCut(const Poly &p, float x0, float x1, float z0, float z1) {
    return clipPoly(clipPoly(clipPoly(clipPoly(p, {x0, 0}, {1, 0}), {x1, 0}, {-1, 0}), {0, z0}, {0, 1}), {0, z1}, {0, -1});
  }
  static Poly wIn(const Poly &p, float d) {
    return insetPoly(p, [d](vec2) { return d; });
  }
  static Poly wLine(const Poly &pad) {
    return insetPoly(pad, [](vec2 n) { return fabsf(n.x) > .995f ? WALK_AV : fabsf(n.y) > .995f ? WALK_ST : BWAY_WALK; });
  }  // building line behind the sidewalks
  static bool wHas(const Poly &p, vec2 q) {
    float s = polyArea(p) > 0 ? 1.f : -1.f;
    for (size_t k = 0; k < p.size(); k++) {
      vec2 a = p[k], e = p[(k + 1) % p.size()] - a;
      if ((e.x * (q.y - a.y) - e.y * (q.x - a.x)) * s < 0) return false;
    }
    return p.size() > 2;
  }
  static WWall wSide(vec2 a, vec2 b, float y = CURB) {
    vec3 e{b.x - a.x, 0, b.y - a.y};
    float L = len(e);
    vec3 r = norm(e);
    return {{a.x, y, a.y}, r, cross(r, vec3{0, 1, 0}), L};
  }  // from left foot to right foot
  static std::vector<WWall> wWalls(const Poly &p, float y = CURB) {
    std::vector<WWall> o;
    bool f = polyArea(p) > 0;
    for (size_t i = 0; i < p.size(); i++) {
      vec2 a = p[i], c = p[(i + 1) % p.size()];
      if (f) std::swap(a, c);
      if (len(c - a) > .3f) o.push_back(wSide(a, c, y));
    }
    return o;
  }
  static WWall wFace(const Poly &p, vec2 n) {
    WWall b{};
    float bd = -2;
    for (auto &w : wWalls(p)) {
      float d = w.n.x * n.x + w.n.z * n.y;
      if (d > bd) {
        bd = d;
        b = w;
      }
    }
    return b;
  }  // the wall that looks most in direction n
  MB wAt(const WWall &w) { return facade(w.o, w.r, w.n); }
  static vec3 wPt(const WWall &w, float x, float y, float z) { return w.o + w.r * x + vec3{0, y, 0} + w.n * z; }
  static Finish wStyle(int st, unsigned c) {
    return st < 10 ? S(c, M_FACADE, .9f, 0, st / 8.f) : S(c, M_CURTAIN, .1f, 0, (st - 10) / 8.f);
  }  // 0..7 a masonry wall with windows, 10.. a glass curtain wall
  // One wall of windows as a single quad, its bays fitted to the width.
  void wSkin(const WWall &w, float y0, float y1, Finish f, int seed, float x0 = 0, float x1 = -1) {
    if (x1 < 0) x1 = w.w;
    bool win = f.mat == M_FACADE || f.mat == M_CURTAIN;
    float b = f.mat == M_CURTAIN ? 1.6f : 3.2f, u = win ? (seed % 89 + 1) * 64.f : 0, L = win ? std::max(1.f, roundf((x1 - x0) / b)) * b : x1 - x0;
    MB m = wAt(w);
    m.st = f;
    m.quadUV({x0, y0, 0}, {x1, y0, 0}, {x1, y1, 0}, {x0, y1, 0}, {u, y0, u + L, y1});
  }
  void wPiers(const WWall &w, float y0, float y1, float bay, float half, float d, Finish f, float x0 = 0, float x1 = -1) {
    if (x1 < 0) x1 = w.w;
    int n = std::max(1, (int)roundf((x1 - x0) / bay));
    MB m = wAt(w);
    m.st = f;
    for (int i = 0; i <= n; i++) {
      float x = clampf(lerp(x0, x1, (float)i / n), x0 + half, x1 - half);
      m.bbox({x - half, y0, -.02f}, {x + half, y1, d}, 20);
    }
  }
  void wBelt(const WWall &w, float y, float h, float d, Finish f) {
    MB m = wAt(w);
    m.st = f;
    m.bbox({-d, y, -.02f}, {w.w + d, y + h, d}, 16);
  }
  enum { WM_NOSOLID = 1, WM_PLAINTOP = 2, WM_PIERS = 4, WM_CORNICE = 8 };
  // A block of building over a convex outline, y measured from the pavement. On the side that faces "shops" the wall starts above them: they have rooms of
  // their own.
  void wMass(const Poly &p, float y0, float y1, Finish f, int seed, bool nr, int k = 0, unsigned trim = 0xb0a894, vec3 shops = {0, 0, 0}) {
    if (p.size() < 3) return;
    bool brick = f.mat == M_FACADE && (f.param < .06f || f.param > .8f);
    auto ws = wWalls(p);
    auto foot = [&](const WWall &w) { return nr && dot(w.n, shops) > .99f ? 4.3f : y0; };
    for (auto &w : ws) wSkin(w, foot(w), y1, f, seed);
    padPoly(p, CURB + y1, S(0x5e5850, M_ROOF, .9f), Finish(), 0);
    Finish t = S(trim, M_STONE, .8f, 0, 1);
    if (k & WM_CORNICE)
      for (auto &w : ws) {
        wBelt(w, y1 - .9f, .9f, .55f, t);
        if (nr) wBelt(w, y1 - 1.7f, .35f, .2f, t);
      }
    if (!nr) return;
    if (!(k & WM_NOSOLID)) solidPoly(p, y0 < .5f ? 0 : CURB + y0, CURB + y1, SF_CONCRETE);
    if (!(k & WM_PLAINTOP))
      for (auto &w : ws) {
        MB m = wAt(w);
        m.st = f.mat == M_CURTAIN ? S(0x3a3e42, M_METAL, .5f, 0, .4f) : S(f.col * .92f, brick ? M_BRICK : M_STONE, .9f, 0, .7f);
        m.bbox({0, y1, -.3f}, {w.w, y1 + .95f, .02f}, 4);
        m.st = t;
        m.bbox({-.05f, y1 + .95f, -.36f}, {w.w + .05f, y1 + 1.1f, .08f});
      }
    if (k & WM_PIERS)
      for (auto &w : ws)
        wPiers(w, foot(w), y1 - (k & WM_CORNICE ? 1.7f : 0), f.mat == M_CURTAIN ? 6.4f : 6.4f, f.mat == M_CURTAIN ? .09f : .42f,
               f.mat == M_CURTAIN ? .22f : .28f,
               f.mat == M_CURTAIN ? S(0x8a9094, M_METAL, .35f, 0, .8f)
               : brick            ? S(f.col, M_BRICK, .9f, 0, .5f)
                                  : S(f.col * 1.03f, M_STONE, .85f, 0, .5f));
  }
  // Rooftop plant: a bulkhead both versions show, and the small stuff up close.
  void wRoof(const Poly &p, float y, int seed, bool nr, bool tank = false) {
    Rng r(seed * 13 + 5);
    vec2 lo{1e9f, 1e9f}, hi{-1e9f, -1e9f}, c{0, 0};
    for (vec2 q : p) {
      lo = {std::min(lo.x, q.x), std::min(lo.y, q.y)};
      hi = {std::max(hi.x, q.x), std::max(hi.y, q.y)};
      c = c + q * (1.f / p.size());
    }
    float W = hi.x - lo.x, D = hi.y - lo.y, h = r.r(3.5f, 6);
    MB m = mb();
    m.st = S(0x7a7468, M_BRICK, .9f, 0, .5f);
    Poly q = wCut(p, c.x - W * .2f, c.x + W * .18f, c.y - D * .22f, c.y + D * .16f);
    if (q.size() > 2) wMass(q, y, y + h, S(0x7a7468, M_BRICK, .9f), seed, nr, WM_PLAINTOP);
    if (!nr) return;
    for (int i = 0; i < 7; i++) {
      vec2 a{r.r(lo.x + 2, hi.x - 2), r.r(lo.y + 2, hi.y - 2)};
      float s = r.r(.7f, 1.5f), g = r.r(1, 2.2f);
      if (!wHas(wIn(p, 2.2f), a) || wHas(wIn(q, -2), a)) continue;
      m.st = S(0x9a9ea0, M_METAL, .5f, 0, .4f);
      m.bbox({a.x - s, CURB + y, a.y - s * .7f}, {a.x + s, CURB + y + g, a.y + s * .7f}, 4);
      m.st = S(0x4a4e50, M_CORRUGATE, .6f);
      m.bbox({a.x - s * .8f, CURB + y + g, a.y - s * .5f}, {a.x + s * .8f, CURB + y + g + .12f, a.y + s * .5f}, 4);
    }
    if (tank) waterTower({lerp(lo.x, hi.x, .74f), CURB + y, lerp(lo.y, hi.y, .3f)}, 1.15f);
  }

  // ---- signs ----
  static Finish wVideo(int ch, float em = .30f) { return S(0xffffff, M_SCREEN, .5f, em, (ch & 15) / 16.f); }
  void wBoard(const WWall &w, float x, float y, float W, float H, vec4 uv, float em, bool nr, float out = .6f,
              int video = -1) {  // a framed board standing off the wall; video >= 0 shows that channel instead of a picture
    MB m = wAt(w);
    float b = std::min(.28f, W * .03f);
    if (nr) {
      m.st = S(0x202226, M_METAL, .5f, 0, .2f);
      m.bbox({x, y, -.02f}, {x + W, y + H, out}, 16);
      m.st = S(video >= 0 ? 0x34383c : 0x5a5e60, M_METAL, .4f, 0, .5f);
      for (float q : {y, y + H - b}) m.bbox({x, q, out}, {x + W, q + b, out + .09f}, 16);
      for (float q : {x, x + W - b}) m.bbox({q, y + b, out}, {q + b, y + H - b, out + .09f}, 16);
    }
    if (video >= 0) {
      m.st = wVideo(video);
      m.quadUV({x + b, y + b, out + .03f}, {x + W - b, y + b, out + .03f}, {x + W - b, y + H - b, out + .03f}, {x + b, y + H - b, out + .03f}, {0, 0, 1, 1});
      return;
    }
    decal(m, {x + b, y + b, out + .03f}, {W - 2 * b, 0, 0}, {0, H - 2 * b, 0}, uv, em);
    if (nr && W > 6) {
      m.st = S(0x3a3e40, M_METAL, .5f);
      int n = (int)(W / 3);
      for (int i = 0; i < n; i++) {
        float c = x + (i + .5f) * W / n;
        m.bbox({c - .03f, y - .25f, out}, {c + .03f, y - .19f, out + 1.1f});
        m.st = S(0xfff0d0, M_GLOW, .5f, .16f);
        m.bbox({c - .26f, y - .18f, out + .95f}, {c + .26f, y - .06f, out + 1.15f});
        m.st = S(0x3a3e40, M_METAL, .5f);
      }
    }  // flood lamps on arms
  }
  // Fills part of a wall with a patchwork of video and printed boards. Stepping through the pictures keeps neighbours different.
  void wSigns(const WWall &w, float x0, float x1, float y0, float y1, int seed, bool nr, float maxW = 15) {
    Rng r(seed * 31 + 7);
    int a = r.i(16), t2 = r.i(12), c = r.i(16);
    auto wide = [&] {
      a = (a + 5) & 15;
      return twWide[a];
    };
    float x = x0;
    while (x1 - x > 5) {
      float W = std::min(x1 - x, r.r(8, maxW));
      if (x1 - x - W < 5) W = x1 - x;
      float y = y0;
      while (y1 - y > 3.2f) {
        float R = y1 - y, H;
        int t = r.i(10), v = -1;
        vec4 uv = twWide[0];
        if (t < 4 && R > W * 1.9f && W < 12) {
          H = W * 2;
          uv = twTall[t2 = (t2 + 5) % 12];
          if (H > R) H = R;
        } else if (t < 7 && R > W * .5f) {
          H = W * .5f;
          uv = wide();
        } else {
          v = c = (c + 7) & 15;
          H = std::min(R, W * r.r(.55f, .85f));
          if (R - H < 3.2f) H = R;
        }
        wBoard(w, x + .2f, y + .2f, W - .4f, H - .4f, uv, .075f, nr, r.r(.35f, 1.3f), v);
        y += H;
      }
      x += W;
    }
  }
  // Letters on a dark raceway, for names over doors and along roofs.
  void wName(const WWall &w, float cx, float y, float h, vec4 uv, float em, float z = .12f) {
    float W = h * fabsf((uv.z - uv.x) / (uv.w - uv.y));
    MB m = wAt(w);
    decal(m, {cx - W * .5f, y, z}, {W, 0, 0}, {0, h, 0}, uv, em);
  }
  void wBlade(const WWall &w, float x, float y, float h, float d, vec4 uv, bool nr,
              unsigned edge = 0x8a1a1a) {  // sign standing out over the sidewalk, read from both sides
    MB m = wAt(w);
    m.st = S(edge, M_METAL, .5f, 0, .1f);
    m.bbox({x - .18f, y, .5f}, {x + .18f, y + h, .5f + d});
    decal(m, {x - .19f, y + .12f, .56f}, {0, 0, d - .12f}, {0, h - .24f, 0}, uv, .12f);
    decal(m, {x + .19f, y + .12f, .44f + d}, {0, 0, .12f - d}, {0, h - .24f, 0}, uv, .12f);
    if (!nr) return;
    m.st = S(0x2a2c2e, M_METAL, .5f);
    for (float q : {y + h * .12f, y + h * .5f, y + h * .88f}) m.bbox({x - .05f, q, 0}, {x + .05f, q + .1f, .5f});
    m.st = S(0xffd890, M_GLOW, .5f, .10f);
    int n = (int)(h / .42f);
    for (int i = 0; i <= n; i++) {
      float q = y + h * i / n;
      for (float z : {.5f, .5f + d}) m.box({x, q, z}, {.05f, .05f, .05f});
    }
  }
  // A row of bulbs as small quads facing out of the wall frame.
  static void wBulbs(MB &m, vec3 a, vec3 b, vec3 up, float step, float s = .07f) {
    vec3 d = b - a;
    float L = len(d);
    d = d / L;
    int n = std::max(1, (int)(L / step));
    for (int i = 0; i <= n; i++) {
      vec3 c = a + d * (L * i / n);
      m.quad(c - d * s - up * s, c + d * s - up * s, c + d * s + up * s, c - d * s + up * s);
    }
  }
  // Theatre canopy with the title on three sides, doors and poster cases under it.
  void wMarquee(const WWall &w, float cx, float W, int show, bool nr, float D = 4.1f) {
    const float y0 = 4.0f, y1 = 6.1f;
    float a = cx - W * .5f, b = cx + W * .5f;
    MB m = wAt(w);
    m.st = S(0x7a1c1c, M_CARPAINT, .4f);
    m.bbox({a, y0, 0}, {b, y1, D}, 16);
    vec4 t = twShow[show % 16];
    decal(m, {a + .15f, y0 + .15f, D + .02f}, {W - .3f, 0, 0}, {0, y1 - y0 - .3f, 0}, t, .20f);
    vec4 s = t;
    s.z = lerp(t.x, t.z, .5f);
    float k = lerp(t.x, t.z, .16f);
    s.x = k;
    s.z = lerp(t.x, t.z, .84f);
    decal(m, {a - .02f, y0 + .15f, .2f}, {0, 0, D - .3f}, {0, y1 - y0 - .3f, 0}, s, .20f);
    decal(m, {b + .02f, y0 + .15f, D - .1f}, {0, 0, .3f - D}, {0, y1 - y0 - .3f, 0}, s, .20f);
    if (!nr) {
      decal(m, {a, 0, .03f}, {W, 0, 0}, {0, 3, 0}, twDoor[show & 1], .06f);
      return;
    }
    m.st = S(0xc89a3a, M_METAL, .3f, 0, .8f);
    for (float q : {y0 - .06f, y1}) m.bbox({a - .08f, q, -.02f}, {b + .08f, q + .12f, D + .08f}, 16);
    m.st = S(0xffe0a0, M_GLOW, .5f, .22f);
    vec3 up{0, 1, 0};
    for (float q : {y0 + .10f, y1 - .10f}) {
      wBulbs(m, {a + .1f, q, D + .035f}, {b - .1f, q, D + .035f}, up, .42f);
      wBulbs(m, {a - .035f, q, .2f}, {a - .035f, q, D - .1f}, up, .42f);
      wBulbs(m, {b + .035f, q, D - .1f}, {b + .035f, q, .2f}, up, .42f);
    }
    m.st = S(0xffd890, M_GLOW, .5f, .12f);
    for (float z = .5f; z < D; z += .8f) wBulbs(m, {a + .3f, y0 - .075f, z}, {b - .3f, y0 - .075f, z}, {0, 0, 1}, .8f, .09f);  // the bulbs under the canopy
    m.st = S(0x3a3e42, M_METAL, .5f);
    for (float q : {a + .6f, b - .6f}) m.cyl({q, y1, D - .5f}, {q, y1 + 3, .02f}, .04f, .04f, 6, false);
    int nd = std::max(1, (int)(W * .62f / 3.6f));
    float dw = W * .62f / nd;
    for (int i = 0; i < nd; i++) decal(m, {cx - W * .31f + i * dw, 0, .03f}, {dw - .1f, 0, 0}, {0, 2.75f, 0}, twDoor[show & 1], .07f);
    for (float s2 : {-1.f, 1.f})
      for (int i = 0; i < 2; i++) {
        float x = cx + s2 * (W * .34f + .75f + i * 1.5f) - .6f;
        m.st = S(0xb8862a, M_METAL, .3f, 0, .8f);
        m.bbox({x - .07f, .72f, 0}, {x + 1.27f, 3.26f, .10f}, 16);
        decal(m, {x, .79f, .115f}, {1.2f, 0, 0}, {0, 2.4f, 0}, twTall[(show + i * 5 + (s2 > 0 ? 3 : 0)) % 12], .05f);
      }
    vec3 c = wPt(w, cx, y0 - .8f, D * .6f);
    wLamp(c, {1.5f, 1.15f, .7f}, W * .9f);
    solid(SOL_BOX, wPt(w, cx, 0, D * .5f), {W * .5f, 0, D * .5f}, atan2f(w.r.z, w.r.x), CURB + y0 - .06f, CURB + y1 + .1f, CURB + y1 + .1f, SF_METAL, true);
  }
  // Ground floor of glass with shops behind it; kinds pick the room and the name above.
  void wGlass(const WWall &w, float x0, float x1, int kind, bool nr, float h = 4.3f, unsigned trim = 0x2c3034, bool posh = false) {
    MB m = wAt(w);
    m.st = S(trim, M_METAL, .5f, 0, .3f);
    int n = std::max(1, (int)roundf((x1 - x0) / 9));
    for (int i = 0; i < n; i++) {
      float a = lerp(x0, x1, (float)i / n), b = lerp(x0, x1, (i + 1.f) / n), g = std::min(b - a, 22.f);
      int k = kind + i * 3;
      float u = (k * 5 % 56) * 25.2f + 3;
      m.st = S(0xffffff, M_SHOPWIN, .1f);
      m.quadUV({a + .2f, .35f, .02f}, {b - .2f, .35f, .02f}, {b - .2f, 2.95f, .02f}, {a + .2f, 2.95f, .02f}, {u, .35f, u + g - .4f, 2.95f});
      if (posh) {
        m.st = S(trim, M_METAL, .4f, 0, .5f);
        m.quad({a, 2.95f, .15f}, {b, 2.95f, .15f}, {b, h, .15f}, {a, h, .15f});
        float W = std::min(b - a - .8f, 6.4f), c = (a + b) * .5f;
        decal(m, {c - W * .5f, 3.02f + (h - 3 - W * .115f) * .5f, .17f}, {W, 0, 0}, {0, W * .115f, 0}, twPosh[k & 7], .10f);
      } else {
        m.st = S({.85f, .85f, .85f}, M_SIGN, .5f, .09f, 1);
        m.quadUV({a + .3f, 3.1f, .16f}, {b - .3f, 3.1f, .16f}, {b - .3f, h - .1f, .16f}, {a + .3f, h - .1f, .16f}, tShop[k % (int)tShop.size()]);
      }
      if (!nr) continue;
      m.st = S(trim, M_METAL, .45f, 0, .4f);
      m.bbox({a, 0, -.02f}, {b, .35f, .10f}, 16);
      m.bbox({a, 2.95f, -.02f}, {b, h, .14f}, 16);
      m.bbox({a - .2f, 0, -.02f}, {a + .2f, h, .22f}, 16);
      int q = std::max(2, (int)((b - a) / 1.9f));
      for (int j = 1; j < q; j++) {
        float x = lerp(a, b, (float)j / q);
        m.bbox({x - .035f, .35f, 0}, {x + .035f, 2.95f, .08f}, 16);
      }
      m.st = S(0xd8dcde, M_METAL, .25f, 0, .9f);
      m.bbox({a + (b - a) * .5f + .08f, .95f, .1f}, {a + (b - a) * .5f + .12f, 1.6f, .15f});
    }
  }
  // Detailed storefronts from the skate block's builder, about ten metres each.
  void wShops(const WWall &w, float x0, float x1, int seed, bool nr, int open = 0) {
    const float h = 4.3f;
    if (!nr) {
      wGlass(w, x0, x1, seed, false, h);
      return;
    }
    MB m = wAt(w);
    Rng r(seed * 7 + 3);
    int n = std::max(1, (int)roundf((x1 - x0) / 9.5f));
    for (int i = 0; i < n; i++) {
      float sw = (x1 - x0) / n;
      storefront(m, x0 + i * sw, sw, (seed * 5 + i * 7) % (int)shops().size(), h, 0x5a5650, r, r.chance(.08f), (i ? 0 : open & 1) | (i < n - 1 ? 0 : open & 2));
    }
  }
  void wLamp(vec3 p, vec3 c, float r) { lights.push_back({p, c, r, {0, 0, 0}, 0}); }

  // ---- masonry ----
  // Round-headed window or doorway laid on a wall: glass, raised surround with a keystone, bars.
  static void wArch(MB &m, float cx, float y, float w, float h, Finish glass, Finish trim, float d, float uSeed = 0, int bars = 2) {
    const int N = 8;
    float r = w * .5f, ys = y + h - r;
    m.st = glass;
    uint32_t c = m.vert({cx, ys, .03f}, {0, 0, 1}, {uSeed + r, ys});
    for (int i = 0; i <= N; i++) {
      float a = PI * i / N;
      m.vert({cx + cosf(a) * r, ys + sinf(a) * r, .03f}, {0, 0, 1}, {uSeed + r + cosf(a) * r, ys + sinf(a) * r});
    }
    for (int i = 0; i < N; i++) m.tri(c, c + 1 + i, c + 2 + i);
    m.quadUV({cx - r, y, .03f}, {cx + r, y, .03f}, {cx + r, ys, .03f}, {cx - r, ys, .03f}, {uSeed, y, uSeed + w, ys});
    m.st = trim;
    float t = std::min(.5f, w * .13f);
    for (float s : {-1.f, 1.f}) m.bbox({cx + (s < 0 ? -r - t : r), y, 0}, {cx + (s < 0 ? -r : r + t), ys, d}, 16);
    for (int i = 0; i < N; i++) {
      float a = PI * i / N, b = PI * (i + 1) / N;
      vec3 p{cx + cosf(a) * r, ys + sinf(a) * r, 0}, q{cx + cosf(b) * r, ys + sinf(b) * r, 0}, P{cx + cosf(a) * (r + t), ys + sinf(a) * (r + t), 0},
          Q{cx + cosf(b) * (r + t), ys + sinf(b) * (r + t), 0}, z{0, 0, d};
      m.quad(p + z, P + z, Q + z, q + z);
      m.quad(P, Q, Q + z, P + z);
      m.quad(q, p, p + z, q + z);
    }
    m.bbox({cx - t * .7f, ys + r - .1f, 0}, {cx + t * .7f, ys + r + t * 1.5f, d * 1.5f}, 16);
    if (bars) {
      m.st = S(0x3a3a34, M_METAL, .5f, 0, .5f);
      for (int i = 1; i <= bars; i++) {
        float x = cx - r + w * i / (bars + 1), dx = fabsf(x - cx);
        m.bbox({x - .06f, y, .03f}, {x + .06f, ys + sqrtf(std::max(0.f, r * r - dx * dx)), .10f}, 16);
      }
      for (float q : {ys, y + (ys - y) * .5f}) m.bbox({cx - r, q - .06f, .03f}, {cx + r, q + .06f, .10f}, 16);
    }
  }
  static void wColumn(MB &m, vec3 p, float r, float h, Finish f, int seg = 14) {  // base mouldings, tapered shaft, leafy capital, abacus
    m.st = f;
    m.bbox({p.x - r * 1.45f, p.y, p.z - r * 1.45f}, {p.x + r * 1.45f, p.y + r * .5f, p.z + r * 1.45f}, 4);
    lathe(m, p, {0, 1, 0},
          {{r * 1.35f, r * .5f},
           {r * 1.4f, r * .7f},
           {r * 1.2f, r * .9f},
           {r, r * 1.15f},
           {r * .98f, h * .4f},
           {r * .84f, h - r * 2.5f},
           {r * .95f, h - r * 2.4f},
           {r * .95f, h - r * 1.6f},
           {r * 1.4f, h - r * .45f}},
          seg);
    for (int i = 0; i < 8; i++) {
      float a = TAU * (i + .5f) / 8;
      vec3 d{cosf(a), 0, sinf(a)}, s{-d.z, 0, d.x}, q = p + d * (r * .95f) + vec3{0, h - r * 2.35f, 0};
      m.quad(q - s * (r * .28f), q + s * (r * .28f), q + s * (r * .2f) + d * (r * .42f) + vec3{0, r * 1.45f, 0},
             q - s * (r * .2f) + d * (r * .42f) + vec3{0, r * 1.45f, 0});
    }
    m.bbox({p.x - r * 1.4f, p.y + h - r * .45f, p.z - r * 1.4f}, {p.x + r * 1.4f, p.y + h, p.z + r * 1.4f});
  }
  void wBalustrade(vec3 a, vec3 b, Finish f, float h = .95f, bool rl = true,
                   const char *nm = "Stone Balustrade") {  // piers, turned balusters and a broad rail that can be ground
    vec3 d = b - a;
    float L = len(d);
    d = d / L;
    MB m = mb();
    float yaw = atan2f(d.z, d.x);
    m.X = mAt(a, yaw);
    m.st = f;
    int n = std::max(1, (int)roundf(L / 4.2f));
    m.bbox({0, 0, -.2f}, {L, .16f, .2f});
    m.bbox({-.05f, h - .16f, -.23f}, {L + .05f, h, .23f});
    for (int i = 0; i <= n; i++) {
      float x = clampf(L * i / n, .3f, L - .3f);
      m.bbox({x - .3f, 0, -.25f}, {x + .3f, h + .02f, .25f}, 4);
    }
    int k = (int)(L / .42f);
    for (int i = 0; i < k; i++) {
      float x = (i + .5f) * L / k;
      m.cyl({x, .16f, 0}, {x, h * .5f, 0}, .06f, .10f, 6, false);
      m.cyl({x, h * .5f, 0}, {x, h - .16f, 0}, .10f, .05f, 6, false);
    }
    solid(SOL_BOX, (a + b) * .5f, {L * .5f, 0, .22f}, yaw, a.y - .1f, a.y + h, a.y + h, SF_CONCRETE, true);
    if (rl) rail({a + vec3{0, h + .01f, 0}, b + vec3{0, h + .01f, 0}}, SF_CONCRETE, nm);
  }
  static void wFigure(MB &m, vec3 p, float yaw, float h, Finish f, int pose = 0) {  // draped stone or bronze figure, front along +x
    mat4 X = m.X;
    m.X = X * mAt(p, yaw);
    m.st = f;
    float s = h / 1.8f;
    auto q = [&](float x, float y, float z) { return vec3{x * s, y * s, z * s}; };
    Ring r[] = {{q(0, 0, 0), q(.24f, 0, 0), q(0, 0, .28f), f.col, f.mat, f.rough},     {q(.02f, .5f, 0), q(.17f, 0, 0), q(0, 0, .22f), f.col, f.mat, f.rough},
                {q(0, .95f, 0), q(.15f, 0, 0), q(0, 0, .20f), f.col, f.mat, f.rough},  {q(.02f, 1.3f, 0), q(.15f, 0, 0), q(0, 0, .23f), f.col, f.mat, f.rough},
                {q(0, 1.47f, 0), q(.10f, 0, 0), q(0, 0, .19f), f.col, f.mat, f.rough}, {q(0, 1.54f, 0), q(.06f, 0, 0), q(0, 0, .06f), f.col, f.mat, f.rough}};
    m.loft(r, 6, 10);
    m.ball(q(.02f, 1.66f, 0), q(.10f, .13f, .09f), 9, 7);
    auto arm = [&](vec3 a, vec3 b, vec3 c) {
      m.cyl(a, b, .055f * s, .05f * s, 6, false);
      m.cyl(b, c, .05f * s, .035f * s, 6);
    };
    if (pose == 0) {
      arm(q(0, 1.42f, .2f), q(.05f, 1.12f, .28f), q(.2f, .95f, .22f));
      arm(q(0, 1.42f, -.2f), q(.05f, 1.12f, -.28f), q(.22f, 1.05f, -.12f));
    } else {
      arm(q(0, 1.42f, .2f), q(.12f, 1.62f, .36f), q(.2f, 1.95f, .36f));
      arm(q(0, 1.42f, -.2f), q(-.02f, 1.12f, -.32f), q(.1f, 1.02f, -.16f));
    }
    m.X = X;
  }
  // A flight of steps up the local +x axis from p (foot, middle): n risers over half width hw. Solid all the way down.
  void wSteps(vec3 p, float yaw, int n, float rise, float tread, float hw, Finish f, bool nose = true) {
    vec3 d = yawDir(yaw);
    MB m = mb();
    m.X = mAt(p, yaw);
    for (int i = 0; i < n; i++) {
      float x = i * tread, y = (i + 1) * rise;
      m.st = f;
      m.bbox({x, 0, -hw}, {x + tread, y, hw}, 6);
      if (nose) {
        m.st = S(f.col * .72f, M_STONE, .8f, 0, 1);
        m.bbox({x - .015f, y - .045f, -hw}, {x + .02f, y + .003f, hw}, 6);
      }
      solid(SOL_BOX, p + d * (x + tread * .5f), {tread * .5f, 0, hw}, yaw, 0, p.y + y, p.y + y, SF_CONCRETE);
    }
  }
  // Sloped cheek block beside a flight, ground as a hubba; from the foot a (top height ya) to the head b (yb).
  void wHubba(vec3 a, vec3 b, float hw, float lift, Finish f, const char *nm = "Hubba Ledge") {
    vec3 d = flat(b - a);
    float L = len(d);
    d = d / L;
    vec3 s{-d.z, 0, d.x};
    MB m = mb();
    m.st = f;
    vec3 A = a + vec3{0, lift, 0}, B = b + vec3{0, lift, 0}, a0{a.x, 0, a.z}, b0{b.x, 0, b.z};
    for (float q : {-1.f, 1.f}) {
      vec3 o = s * (q * hw);
      if (q > 0)
        m.quad(a0 + o, b0 + o, B + o, A + o);
      else
        m.quad(b0 + o, a0 + o, A + o, B + o);
    }
    vec3 o = s * hw;
    m.quad(a0 - o, a0 + o, A + o, A - o);
    m.quad(b0 + o, b0 - o, B - o, B + o);
    m.st = S(f.col * 1.08f, M_STONE, .5f, 0, 1);
    m.quad(A + s * (hw + .04f) + vec3{0, .02f, 0}, B + s * (hw + .04f) + vec3{0, .02f, 0}, B - s * (hw + .04f) + vec3{0, .02f, 0},
           A - s * (hw + .04f) + vec3{0, .02f, 0});
    solid(SOL_WEDGE, (a + b) * .5f, {L * .5f, 0, hw}, atan2f(d.z, d.x), 0, A.y, B.y, SF_CONCRETE, true);
    for (float q : {-1.f, 1.f}) rail({B + s * (q * hw) + vec3{0, .02f, 0}, A + s * (q * hw) + vec3{0, .02f, 0}}, SF_CONCRETE, nm);
  }
  // A drivable slope of concrete or timber from a to b (middle of the low and the high end), with its underside closed.
  void wSlope(vec3 a, vec3 b, float hw, Finish top, Finish side, int surf, bool nr, float thick = -1) {
    bool up = b.y >= a.y;
    if (!up) std::swap(a, b);
    vec3 d = flat(b - a);
    float L = len(d), yaw = atan2f(d.z, d.x);
    d = d / L;
    vec3 s = vec3{-d.z, 0, d.x} * hw;
    auto lo = [&](vec3 p) { return vec3{p.x, thick < 0 ? 0 : p.y - thick, p.z}; };
    MB m = mb();
    m.st = top;
    m.quad(a + s, b + s, b - s, a - s);
    m.st = side;
    m.quad(lo(a) + s, lo(b) + s, b + s, a + s);
    m.quad(lo(b) - s, lo(a) - s, a - s, b - s);
    m.quad(lo(b) + s, lo(b) - s, b - s, b + s);
    if (thick >= 0) m.quad(lo(a) - s, lo(b) - s, lo(b) + s, lo(a) + s);
    if (nr) solid(SOL_WEDGE, (a + b) * .5f, {L * .5f, 0, hw}, yaw, thick < 0 ? 0 : a.y - thick, a.y, b.y, surf);
  }
  void wBeam(MB &m, vec3 a, vec3 b, float w, float h) {
    mat4 X = m.X;
    m.X = X * mTrans((a + b) * .5f) * mQuat(qbasis(norm(b - a), fabsf(norm(b - a).y) > .95f ? vec3{1, 0, 0} : vec3{0, 1, 0}));
    m.box({0, 0, 0}, {len(b - a) * .5f, h, w}, 3);
    m.X = X;
  }
  void wFlag(vec3 p, float h, int seed) {
    MB m = mb();
    m.st = S(0xd8dade, M_METAL, .3f, 0, .8f);
    m.cyl(p, p + vec3{0, h, 0}, .09f, .05f, 8, false);
    m.st = S(0xd8b040, M_METAL, .3f, 0, .9f);
    m.ball(p + vec3{0, h + .12f, 0}, {.14f, .14f, .14f}, 8, 6);
    float t = seed * 1.7f;
    const int N = 8;
    vec3 d = norm(vec3{1, 0, .35f});
    float W = h * .28f, H = W * .56f;
    auto q = [&](float u, float v) {
      return p + vec3{0, h - .1f - H * (1 - v) - u * u * W * .10f, 0} + d * (u * W) + vec3{-d.z, 0, d.x} * (sinf(u * 7 + t) * .16f * W * .4f * u);
    };
    vec4 r = tFlag;
    m.st = S(0xffffff, M_SIGN, .8f, 0, 0);
    for (int i = 0; i < N; i++) {
      float u0 = (float)i / N, u1 = (i + 1.f) / N;
      m.quadUV(q(u0, 0), q(u1, 0), q(u1, 1), q(u0, 1), {lerp(r.x, r.z, u0), r.y, lerp(r.x, r.z, u1), r.w});
    }
  }

  // ---- streets around our blocks ----
  // Lamps and clutter along the kerbs (posts() sets the signals). trees: every other lamp gap gets one.
  void wKerb(const Block &b, bool trees = false) {
    Rng r(b.id * 5 + 1);
    for (auto &p : b.pad) {
      if (fabsf(polyArea(p)) < 120) continue;
      for (auto &w : wWalls(p)) {
        if (w.w < 16 || (b.special == BK_BRYANT && fabsf(w.o.z - 456) < .1f)) continue;
        float yaw = atan2f(w.n.z, w.n.x);
        int n = std::max(1, (int)(w.w / 24));
        for (int i = 0; i < n; i++) {
          float s = (i + .5f) * w.w / n;
          auto at = [&](float q, float in) { return wPt(w, s + q, 0, -in); };
          prop(PR_LAMP, at(0, .55f), yaw);
          int k = r.i(12);
          if (trees && k & 1) prop(PR_TREE_A + r.i(3), at(8, 1.3f), r.r(0, 6));
          if (k == 0) prop(PR_HYDRANT, at(-7, .6f), 0);
          if (k == 2) prop(PR_MAILBOX, at(5, .8f), yaw);
          if (k == 4) {
            prop(PR_NEWSBOX, at(-4, .6f), yaw + PI);
            prop(PR_NEWSBOX, at(-4.6f, .6f), yaw + PI);
          }
          if (k == 6) prop(PR_PHONE, at(6.5f, .8f), yaw + PI);
          if (k == 8) prop(PR_BIKERACK, at(-6, 1.1f), yaw);
          if (k == 10) prop(PR_GARBAGE, at(4.5f, .9f), r.r(0, 6));
        }
      }
    }
    for (int c = 0; c < 4; c++) {
      float sx = c & 1 ? -1.f : 1.f, sz = c & 2 ? -1.f : 1.f;
      vec2 q{(c & 1 ? b.x1 : b.x0) + sx * .8f, (c & 2 ? b.z1 : b.z0) + sz * .8f};
      bool in = false;
      for (auto &p : b.pad) in |= wHas(p, q);
      if (!in) continue;
      prop(PR_TRASH, {q.x + sx * 1.6f, CURB, q.y + sz * .2f}, 0);
    }
  }
  void wStreet(const Block &b, bool nr, bool trees = false) {
    roads(avX(b.i), avX(b.i + 1), stZ(b.n + 1), stZ(b.n));
    walks(b, nr);
    if (nr) wKerb(b, trees);
  }

  // ---- printed art of the west side: billboards, theatre boards, names in stone and neon. Every brand and show is made up ----
  inline static vec4 twWide[16], twTall[12], twShow[16], twBlade[8], twTick[2], twName[10], twCarve[3], twWin[4], twDoor[2], twWork[4], twGate, twClock, twYear,
      twBus[3], twBag, twPort, twCup, twFlag, twPosh[8];
  static void wGrad(Paint &p, unsigned lo, unsigned hi, float x, float y, float w, float h, int n = 48) {
    for (int i = 0; i < n; i++) p.fill(hex(mix3(lo, hi, (i + .5f) / n)), x, y + h * i / n, w, h / n + 1);
  }
  static void wCity(Paint &p, unsigned c, unsigned lit, float y, float h, int seed) {
    Rng r(seed);
    for (float x = 0; x < p.w;) {
      float w = r.r(12, 34), q = h * r.r(.35f, 1);
      p.fill(c, x, y, w - 1, q);
      if (r.chance(.3f)) p.fill(c, x + w * .45f, y + q, 2, h * .18f);
      for (float a = x + 3; a < x + w - 4; a += 5)
        for (float b = y + 4; b < y + q - 5; b += 7)
          if (r.chance(.35f)) p.fill(lit, a, b, 2.4f, 3.6f);
      x += w;
    }
  }
  static void wBottle(Paint &p, float x, float y, float s, unsigned c, unsigned lab) {
    p.poly(c, {{x - 20 * s, y},
               {x + 20 * s, y},
               {x + 21 * s, y + 60 * s},
               {x + 17 * s, y + 74 * s},
               {x + 21 * s, y + 92 * s},
               {x + 9 * s, y + 122 * s},
               {x + 8 * s, y + 150 * s},
               {x - 8 * s, y + 150 * s},
               {x - 9 * s, y + 122 * s},
               {x - 21 * s, y + 92 * s},
               {x - 17 * s, y + 74 * s},
               {x - 21 * s, y + 60 * s}});
    p.fill(lab, x - 20.5f * s, y + 24 * s, 41 * s, 32 * s);
    p.fill(0xe8e0d0, x - 9 * s, y + 150 * s, 18 * s, 9 * s);
    p.fill(0xffffff, x - 14 * s, y + 6 * s, 4 * s, 84 * s, .35f);
  }
  static void wShoe(Paint &p, float x, float y, float s, unsigned a, unsigned b) {
    p.poly(b, {{x - 100 * s, y}, {x + 96 * s, y}, {x + 108 * s, y + 14 * s}, {x + 100 * s, y + 24 * s}, {x - 102 * s, y + 24 * s}});
    p.poly(a, {{x - 100 * s, y + 24 * s},
               {x + 102 * s, y + 24 * s},
               {x + 94 * s, y + 44 * s},
               {x + 50 * s, y + 56 * s},
               {x + 2 * s, y + 92 * s},
               {x - 14 * s, y + 118 * s},
               {x - 66 * s, y + 112 * s},
               {x - 84 * s, y + 104 * s},
               {x - 98 * s, y + 64 * s}});
    p.poly(b, {{x - 90 * s, y + 40 * s}, {x - 20 * s, y + 34 * s}, {x + 40 * s, y + 60 * s}, {x - 22 * s, y + 48 * s}, {x - 88 * s, y + 58 * s}});
    for (int i = 0; i < 5; i++) p.line(0xffffff, x - (18 - i * 14) * s, y + (92 - i * 9) * s, x + (6 + i * 14) * s, y + (100 - i * 10) * s, 4 * s);
  }
  static void wFace(Paint &p, float x, float y, float s, unsigned skin, unsigned hair, unsigned lip) {
    p.disc(hair, x, y + 14 * s, 66 * s, 78 * s);
    p.disc(skin, x, y, 50 * s, 64 * s);
    p.poly(hair, {{x - 54 * s, y + 20 * s}, {x - 10 * s, y + 66 * s}, {x + 54 * s, y + 24 * s}, {x + 50 * s, y + 76 * s}, {x - 50 * s, y + 78 * s}});
    for (float q : {-20.f, 20.f}) {
      p.disc(0xffffff, x + q * s, y + 8 * s, 11 * s, 6 * s);
      p.disc(0x2a3a4a, x + q * s, y + 8 * s, 5 * s);
      p.line(hair, x + (q - 13) * s, y + 20 * s, x + (q + 13) * s, y + 23 * s, 4 * s);
    }
    p.line(hex(rgb(skin) * .8f), x, y, x + 5 * s, y - 14 * s, 3 * s);
    p.disc(lip, x, y - 29 * s, 21 * s, 12 * s);
    p.disc(0xfffaf0, x, y - 27 * s, 16 * s, 6.5f * s);
    p.fill(skin, x - 22 * s, y - 24 * s, 44 * s, 9 * s);
    p.line(lip, x - 20 * s, y - 24 * s, x + 20 * s, y - 24 * s, 3 * s);
    for (float q : {-32.f, 32.f}) p.disc(lip, x + q * s, y - 14 * s, 9 * s, 7 * s, .22f);
  }
  void paintWest() {
    const char *F = F_FUTURA;
    int k = 0;
    auto T = [&](const std::function<void(Paint &)> &f) { twTall[k++] = gAtlas.add(246, 500, f); };
    T([&](Paint &p) {
      wGrad(p, 0x2a3f6a, 0xc8d6e4, 0, 0, 246, 500);
      p.poly(0x1c2f58, {{60, 0}, {112, 0}, {124, 230}, {140, 0}, {196, 0}, {178, 330}, {74, 330}});
      p.fill(0x6a3a1c, 72, 316, 108, 18);
      p.fill(0xe0b050, 116, 314, 20, 22);
      p.poly(0xe8b890, {{76, 334}, {176, 334}, {188, 420}, {64, 420}});
      p.poly(0xf4f0e8, {{60, 400}, {192, 400}, {200, 500}, {52, 500}});
      p.text("PIER 9", F_IMPACT, 84, 123, 130, 0xffffff, 226, 0, 0x0c1a34, 10);
      p.text("DENIM", F_IMPACT, 60, 123, 66, 0xf5c518, 200, 0, 0x0c1a34, 8);
    });
    T([&](Paint &p) {
      wGrad(p, 0x2a0a14, 0x8a5a1c, 0, 0, 246, 500);
      for (int i = 0; i < 30; i++) p.disc(0xffe8a0, 20 + (i * 61) % 210, 60 + (i * 97) % 420, 1.5f + i % 4, -1, .5f);
      p.poly(0xd8a040, {{58, 90}, {188, 90}, {200, 270}, {150, 300}, {96, 300}, {46, 270}});
      p.poly(0xf4d890, {{74, 104}, {100, 104}, {98, 286}, {62, 262}}, .7f);
      p.fill(0x2a1a10, 98, 300, 50, 58);
      p.disc(0xf0c860, 123, 376, 28);
      p.text("ECLAT", F_COPPER, 54, 123, 190, 0x3a1408, 120);
      p.text("DARE TO", F_COPPER, 26, 123, 456, 0xf7e2b0, 200);
      p.text("SPARKLE", F_COPPER, 34, 123, 426, 0xf7e2b0, 210);
      p.text("eau de parfum", F_BRUSH, 30, 123, 46, 0xf7e2b0, 200);
    });
    T([&](Paint &p) {
      p.all(0xf0641a);
      star(p, 0xf58a3a, 123, 280, 260, 16, .55f);
      wShoe(p, 118, 210, 1.02f, 0xf4f4f0, 0x101418);
      p.text("HANGTIME", F_IMPACT, 64, 123, 432, 0xffffff, 226, 0, 0x101418, 9);
      p.text("COURT SHOES", F_COND, 32, 123, 380, 0x101418, 210);
      p.text("HANG AROUND", F_COND, 40, 123, 120, 0xffffff, 220);
      p.text("UP THERE.", F_COND, 40, 123, 76, 0xffffff, 220);
    });
    T([&](Paint &p) {
      p.all(0xd8143a);
      wFace(p, 123, 340, 1.45f, 0xf0c8a8, 0x241010, 0xb00820);
      p.poly(0x1a1014, {{90, 40}, {156, 40}, {156, 120}, {90, 120}});
      p.poly(0xd8a840, {{96, 120}, {150, 120}, {150, 156}, {96, 156}});
      p.poly(0xe01830, {{102, 156}, {144, 156}, {144, 190}, {102, 214}});
      p.text("VAMP", F_IMPACT, 66, 52, 110, 0xffffff, 200, 0, 0, 0, PI / 2);
      p.text("RED No. 9", F_IMPACT, 40, 200, 120, 0xffffff, 200, 0, 0, 0, PI / 2);
    });
    T([&](Paint &p) {
      wGrad(p, 0x3a1008, 0xe8641a, 0, 0, 246, 500);
      for (int i = 0; i < 4; i++) {
        float x = 30 + i * 62;
        p.poly(0x1a0c08, {{x - 20, 150}, {x + 22, 150}, {x + 16, 250}, {x + 30, 330}, {x + 10, 300}, {x - 8, 310}, {x - 26, 350}, {x - 14, 250}});
        p.disc(0x1a0c08, x, 326, 15);
        p.line(0xc8c8c0, x + 28, 330, x + 6, 392, 7);
        p.fill(0xc8c8c0, x - 8, 388, 26, 13);
      }
      p.fill(0x3a4048, 0, 126, 246, 24);
      for (int i = 0; i < 12; i++) p.disc(0xb8bcc0, 12 + i * 21, 138, 6);
      p.text("RIVETS!", F, 78, 123, 440, 0xffe04a, 230, 0, 0x1a0c08, 10);
      p.text("THE HIGH STEEL MUSICAL", F_COND, 24, 123, 88, 0xffffff, 226);
      p.text("NOW IN ITS 6TH YEAR", F_COND, 24, 123, 54, 0xffe04a, 226);
    });
    T([&](Paint &p) {
      wGrad(p, 0x14143a, 0x3a2a7a, 0, 0, 246, 500);
      p.disc(0xf4ecc8, 168, 350, 52);
      p.disc(0x352674, 148, 362, 46);
      wCity(p, 0x08081c, 0xf5c518, 60, 190, 4);
      p.poly(0x08081c, {{88, 60}, {118, 60}, {116, 190}, {124, 210}, {80, 210}, {88, 190}});
      p.disc(0x08081c, 102, 226, 13);
      p.fill(0x08081c, 84, 234, 36, 5);
      p.fill(0x08081c, 90, 236, 24, 16);
      p.text("MIDNIGHT", F_COPPER, 48, 123, 452, 0xffffff, 226);
      p.text("ON MERCER", F_COPPER, 34, 123, 412, 0xf0d890, 210);
      p.text("a jazz love story", F_BRUSH, 32, 123, 28, 0xffffff, 220);
    });
    T([&](Paint &p) {
      p.all(0xf2ead6);
      wFace(p, 123, 290, 1.2f, 0xfaf4e6, 0x8a1a2a, 0xd0204a);
      for (int i = 0; i < 14; i++) {
        float a = TAU * i / 14;
        p.poly(i & 1 ? 0xffffff : 0xd8d0b8,
               {{123 + cosf(a) * 92, 290 + sinf(a) * 108},
                {123 + cosf(a + .3f) * 128, 290 + sinf(a + .3f) * 140},
                {123 + cosf(a + .5f) * 90, 290 + sinf(a + .5f) * 106}},
               .9f);
      }
      p.fill(0x8a1a2a, 0, 0, 246, 132);
      p.text("THE PAPER", F_ROCK, 40, 123, 98, 0xf2ead6, 226);
      p.text("HEIRESS", F_ROCK, 50, 123, 48, 0xf2ead6, 226);
      p.text("\"FOLDS YOU UP!\"", F_COND, 28, 123, 470, 0x8a1a2a, 220);
    });
    T([&](Paint &p) {
      p.all(0x0c0e14);
      p.poly(0xf5e018, {{150, 470}, {70, 260}, {120, 268}, {92, 90}, {196, 316}, {140, 306}, {190, 470}});
      p.text("VOLTAGE", F_IMPACT, 66, 123, 250, 0xffffff, 230, 0, 0x0c0e14, 12);
      p.text("TWICE THE CAFFEINE", F_COND, 24, 123, 60, 0xf5e018, 226);
      p.text("HALF THE SENSE", F_COND, 24, 123, 32, 0xffffff, 226);
    });
    T([&](Paint &p) {
      wGrad(p, 0xf7a8c8, 0x9adcf0, 0, 0, 246, 500);
      p.poly(0xd89a50, {{70, 230}, {176, 230}, {123, 40}});
      for (int i = 0; i < 6; i++) p.line(0xa86a28, 84 + i * 16, 226, 118 + i * 3, 70, 2.5f);
      p.disc(0xf4e6c8, 90, 268, 50);
      p.disc(0x6a3a20, 158, 272, 50);
      p.disc(0xf28aa8, 123, 336, 52);
      p.disc(0xd01830, 130, 396, 15);
      p.line(0x2a6a2a, 130, 408, 146, 434, 4);
      p.text("DOUBLE DIP", F, 52, 123, 466, 0xd01860, 230, 0, 0xffffff, 8);
    });
    T([&](Paint &p) {
      wGrad(p, 0x2a7a8a, 0xf5d890, 0, 0, 246, 500);
      p.disc(0xf5f0d0, 180, 380, 34);
      wCity(p, 0x3a5a5a, 0xf5e8b0, 170, 90, 9);
      p.fill(0x1a5a6a, 0, 0, 246, 172);
      p.poly(0xf4f0e4, {{30, 120}, {216, 120}, {196, 88}, {50, 88}});
      p.fill(0xf4f0e4, 70, 120, 100, 26);
      p.fill(0xd8301f, 106, 146, 22, 34);
      p.text("SEE", F_ROCK, 50, 123, 452, 0x8a1a1a, 200);
      p.text("HOBOKEN", F_ROCK, 56, 123, 398, 0x8a1a1a, 226);
      p.text("FIRST", F_ROCK, 50, 123, 344, 0x8a1a1a, 200);
      p.text("12 MINUTES BY FERRY", F_COND, 24, 123, 40, 0xffffff, 226);
    });
    T([&](Paint &p) {
      p.all(0x101014);
      wGrad(p, 0x5a0808, 0x101014, 0, 120, 246, 200);
      for (float s : {-1.f, 1.f}) {
        p.disc(0xc8102a, 123 + s * 62, 250, 52, 46);
        p.disc(0xc8102a, 123 + s * 22, 236, 24, 20);
        p.fill(0xf4f0e4, 123 + s * 96 - 20, 226, 40, 46);
      }
      star(p, 0xffe04a, 123, 250, 46, 8, .5f);
      p.text("SLUGFEST", F_IMPACT, 60, 123, 440, 0xffe04a, 230);
      p.text("III", F_IMPACT, 60, 123, 378, 0xffffff, 200);
      p.text("KID COBALT vs THE BAKER", F_COND, 24, 123, 150, 0xffffff, 230);
      p.text("THE GARDEN * NOV 23", F_COND, 28, 123, 70, 0xffe04a, 230);
    });
    T([&](Paint &p) {
      wGrad(p, 0x1a3a7a, 0xb8e0f4, 0, 0, 246, 500);
      for (int i = 0; i < 26; i++) star(p, 0xffffff, 10 + (i * 53) % 230, 40 + (i * 89) % 440, 4 + i % 5, 6, .35f);
      p.poly(0xf4a8c0, {{70, 210}, {176, 210}, {144, 268}, {102, 268}});
      p.poly(0xf4d0b0, {{112, 268}, {134, 268}, {132, 330}, {114, 330}});
      p.disc(0xf4d0b0, 123, 346, 17);
      p.disc(0x4a2a1a, 123, 358, 18, 12);
      p.line(0xf4d0b0, 120, 316, 76, 384, 8);
      p.line(0xf4d0b0, 126, 316, 172, 384, 8);
      p.line(0xf4d0b0, 118, 212, 116, 104, 9);
      p.line(0xf4d0b0, 130, 212, 178, 160, 9);
      p.text("NUTCRACKER", F_COPPER, 40, 123, 460, 0xffffff, 230);
      p.text("ON WHEELS", F_COPPER, 34, 123, 422, 0xffffff, 200);
      p.text("HOLIDAY SEASON 2002", F_COND, 24, 123, 40, 0xffffff, 226);
    });
    static const char *BL[8] = {"ORPHEON", "BELVOIR", "MAJESTA", "HALCYON", "HOTEL", "PARKING", "VANDERLYN", "STEAKS"};
    static const unsigned BC[8][2] = {{0x8a1a1a, 0xffe8a0}, {0x14305a, 0xffffff}, {0x2a0a3a, 0xf5c8f0}, {0x0c3a2a, 0xffe04a},
                                      {0x101014, 0xff5040}, {0x1f4fae, 0xffffff}, {0x3a2408, 0xf5c050}, {0x7a1008, 0xfff0d0}};
    for (int i = 0; i < 8; i++)
      twBlade[i] = gAtlas.add(118, 500, [&](Paint &p) {
        p.all(BC[i][0]);
        p.frame(BC[i][1], 6, 4);
        int n = (int)strlen(BL[i]);
        for (int c = 0; c < n; c++) {
          char s[2] = {BL[i][c], 0};
          p.text(s, i == 4 ? F_IMPACT : F_ROCK, std::min(66.f, 440.f / n), 59, 500 - 34 - (c + .5f) * 432 / n, BC[i][1], 92);
        }
      });
    k = 0;
    auto Wd = [&](const std::function<void(Paint &)> &f) { twWide[k++] = gAtlas.add(500, 250, f); };
    Wd([&](Paint &p) {
      p.all(0xc8101c);
      p.poly(0xffffff, {{0, 40}, {500, 96}, {500, 74}, {0, 12}});
      wBottle(p, 62, 22, 1.3f, 0x3a1008, 0xffffff);
      p.text("Fizzwell", F_BRUSH, 128, 300, 156, 0xffffff, 360);
      p.text("COLA   *   SINCE 1911", F_COND, 28, 300, 66, 0x3a0408, 330);
    });
    Wd([&](Paint &p) {
      wGrad(p, 0xe8d8b0, 0x2a7ac8, 0, 0, 500, 250);
      p.poly(0xffffff, {{70, 118}, {330, 134}, {366, 126}, {330, 112}, {70, 102}});
      p.poly(0xd8dce0, {{190, 122}, {130, 40}, {158, 40}, {246, 120}});
      p.poly(0xffffff, {{90, 116}, {50, 176}, {76, 176}, {126, 118}});
      p.disc(0x8a9298, 186, 92, 18, 8);
      for (int i = 0; i < 16; i++) p.disc(0x2a4a6a, 120 + i * 13, 122 + i * .5f, 2.6f);
      p.text("ZEPHYR AIR", F_HELV, 52, 480, 212, 0xffffff, 330, 1);
      p.text("LISBON $299", F_IMPACT, 56, 484, 62, 0xd8301f, 300, 1);
    });
    Wd([&](Paint &p) {
      p.all(0xf5c21a);
      p.fill(0xd8201a, 0, 0, 500, 58);
      p.poly(0xffffff, {{60, 30}, {170, 30}, {188, 176}, {42, 176}});
      p.poly(0xd8201a, {{52, 90}, {178, 90}, {183, 134}, {47, 134}});
      p.text("NOODLES", F_IMPACT, 30, 115, 112, 0xffffff, 116);
      p.disc(0xf4e0a0, 115, 178, 74, 15);
      for (int i = 0; i < 7; i++) p.line(0xd8a850, 60 + i * 18, 178, 70 + i * 16, 184, 4);
      for (int i = 0; i < 3; i++) p.line(0xffffff, 80 + i * 34, 198, 90 + i * 34, 236, 7);
      p.text("STEAMY'S", F_IMPACT, 84, 340, 178, 0xd8201a, 290);
      p.text("3 MINUTES TO HAPPY", F_COND, 30, 340, 104, 0x3a1408, 290);
      p.text("JUST ADD WATER", F_COND, 36, 340, 30, 0xffffff, 280);
    });
    Wd([&](Paint &p) {
      p.all(0x1a7a3c);
      p.disc(0xe0a050, 126, 150, 96, 60);
      p.fill(0x1a7a3c, 20, 60, 220, 84);
      p.fill(0x4a8a2a, 28, 128, 196, 18);
      p.fill(0xf5c518, 36, 116, 180, 14);
      p.fill(0x5a2a14, 30, 88, 192, 30);
      p.fill(0xd8301f, 34, 76, 184, 13);
      p.poly(0xe0a050, {{30, 76}, {222, 76}, {206, 42}, {46, 42}});
      for (int i = 0; i < 16; i++) p.disc(0xf4e6c0, 60 + (i * 37) % 132, 168 + (i * 13) % 34, 3.4f, 2);
      p.text("BIG STACK", F, 72, 366, 172, 0xffffff, 250, 0, 0x0a3a1a, 8);
      p.text("BURGERS", F, 48, 366, 112, 0xf5c518, 240);
      p.text("OPEN ALL NIGHT", F_COND, 32, 366, 56, 0xffffff, 230);
    });
    Wd([&](Paint &p) {
      static const unsigned c[] = {0xd8201a, 0xf0641a, 0xf5c518, 0x1a9a4a, 0x1f5fd8, 0x6a2a9a};
      p.all(0x101014);
      for (int i = 0; i < 6; i++) p.poly(c[i], {{(float)i * 26, 0}, {(float)i * 26 + 26, 0}, {(float)i * 26 + 146, 250}, {(float)i * 26 + 120, 250}});
      p.text("LUMO", F_IMPACT, 118, 372, 160, 0xffffff, 230);
      p.text("FILM * 400", F_COND, 40, 372, 78, 0xf5c518, 220);
      p.text("COLOR YOU CAN HEAR", F_COND, 26, 372, 36, 0xffffff, 220);
    });
    Wd([&](Paint &p) {
      wGrad(p, 0x0a1a2a, 0x2a6a8a, 0, 0, 500, 250);
      wCity(p, 0x060c14, 0x9ae0f0, 40, 150, 21);
      p.fill(0x060c14, 0, 0, 500, 42);
      for (float x : {118.f, 176.f}) p.ring(0xffffff, x, 42, 22, 4);
      p.line(0xffffff, 118, 42, 140, 74, 4);
      p.line(0xffffff, 140, 74, 176, 42, 4);
      p.line(0xffffff, 140, 74, 164, 78, 4);
      p.line(0xf5c518, 140, 82, 158, 112, 13);
      p.line(0xf5c518, 156, 110, 172, 84, 7);
      p.disc(0xf4d0b0, 164, 126, 10);
      p.text("NIGHT COURIER", F_IMPACT, 66, 340, 176, 0xffffff, 300, 0, 0x060c14, 8);
      p.text("HE NEVER BRAKES.", F_COND, 32, 340, 122, 0xf5c518, 290);
      p.text("IN THEATERS NOVEMBER 15", F_COND, 26, 340, 24, 0xffffff, 300);
    });
    Wd([&](Paint &p) {
      p.all(0x1f4fd8);
      p.disc(0x3a6af0, 410, 125, 170);
      p.disc(0x5a8aff, 410, 125, 110);
      p.fill(0x20242a, 374, 36, 74, 160);
      p.fill(0x20242a, 432, 196, 12, 40);
      p.fill(0xb8e0a0, 384, 124, 54, 56);
      for (int i = 0; i < 12; i++) p.fill(0xc8ccd0, 384 + (i % 3) * 19, 48 + (i / 3) * 17, 15, 11);
      p.text("TELESTAR", F_HELV, 60, 176, 168, 0xffffff, 320);
      p.text("CAN EVERYBODY HEAR ME?", F_COND, 30, 176, 108, 0xf5e018, 320);
      p.text("200 MINUTES * $29.99", F_COND, 28, 176, 58, 0xffffff, 310);
    });
    Wd([&](Paint &p) {
      p.all(0xf0186a);
      for (int i = 0; i < 9; i++) p.ring(0xffffff, 400, 125, 14 + i * 16, i & 1 ? 2 : 6);
      p.text("THE BEAT", F_IMPACT, 96, 186, 162, 0xffffff, 330, 0, 0x101014, 10);
      p.text("88.3", F_IMPACT, 90, 186, 66, 0x101014, 300);
    });
    Wd([&](Paint &p) {
      p.all(0x0a1a18);
      p.disc(0xc8a050, 120, 125, 104);
      p.disc(0xf4f0e4, 120, 125, 88);
      for (int i = 0; i < 12; i++) {
        float a = TAU * i / 12;
        p.line(0x101014, 120 + cosf(a) * 70, 125 + sinf(a) * 70, 120 + cosf(a) * 82, 125 + sinf(a) * 82, i % 3 ? 3 : 7);
      }
      p.line(0x101014, 120, 125, 160, 160, 7);
      p.line(0x101014, 120, 125, 90, 178, 5);
      p.line(0xc8102a, 120, 125, 120, 52, 2);
      p.text("MERIDIAN", F_COPPER, 56, 360, 158, 0xe8c878, 250);
      p.text("GENEVE * PARIS * PARAMUS", F_COPPER, 20, 360, 108, 0xe8c878, 250);
    });
    Wd([&](Paint &p) {
      p.all(0x0c6a9a);
      star(p, 0x38b8e8, 390, 130, 190, 14, .6f);
      wBottle(p, 390, 20, 1.35f, 0x40e0a0, 0xffffff);
      p.text("SLAPSHOT", F_IMPACT, 84, 176, 166, 0xffffff, 320, 0, 0x06304a, 9);
      p.text("THE THIRST-AID DRINK", F_COND, 32, 176, 96, 0xf5e018, 310);
    });
    Wd([&](Paint &p) {
      p.all(0x3a1a5a);
      wGrad(p, 0x7a2a6a, 0x2a1040, 0, 0, 500, 250);
      wFace(p, 398, 118, 1.15f, 0xe8b890, 0x5a4a3a, 0xa04040);
      p.poly(0x14141c, {{320, 0}, {476, 0}, {448, 52}, {348, 52}});
      p.text("UP TOO LATE", F, 62, 166, 184, 0xffe04a, 300);
      p.text("TALK * MUSIC * MONKEYS", F_COND, 26, 166, 128, 0xffffff, 300);
      p.text("WITH BUDDY MALONE", F_COND, 30, 166, 76, 0xffe04a, 300);
      p.text("WEEKNIGHTS 1:35", F_COND, 28, 166, 38, 0xffffff, 290);
    });
    Wd([&](Paint &p) {
      p.all(0x103a2a);
      p.frame(0xd8b050, 10, 5);
      p.poly(0xd8b050, {{40, 70}, {180, 70}, {180, 84}, {40, 84}});
      for (int i = 0; i < 5; i++) p.fill(0xd8b050, 50 + i * 27.f, 84, 13, 74);
      p.poly(0xd8b050, {{34, 160}, {186, 160}, {110, 204}});
      p.text("KNICKERBOCKER", F_COPPER, 40, 336, 156, 0xf0e0b0, 270);
      p.text("TRUST", F_COPPER, 52, 336, 104, 0xf0e0b0, 250);
      p.text("YOUR MONEY. OUR VAULT.", F_HELV, 18, 336, 60, 0xf0e0b0, 260);
    });
    static const char *SH[16][2] = {{"RIVETS!", "THE HIGH STEEL MUSICAL * 6TH YEAR"},    {"MIDNIGHT ON MERCER", "\"SMOKY AND SPLENDID\""},
                                    {"THE PAPER HEIRESS", "WINNER * 4 GOLDEN CURTAINS"}, {"HELLO, HOBOKEN!", "A NEW OLD-FASHIONED MUSICAL"},
                                    {"COPPER & LACE", "A DRAMA IN THREE ACTS"},          {"LAST CALL AT LUIGI'S", "THE LONG-RUNNING COMEDY"},
                                    {"SIDEWALK SERENADE", "MATINEES WED SAT SUN"},       {"THE GREAT GASKET", "OPENS NOVEMBER 14"},
                                    {"TWO-DOLLAR TANGO", "STANDING ROOM ONLY"},          {"HOUSE OF CARDIGANS", "FINAL WEEKS"},
                                    {"NIGHT COURIER", "NOW SHOWING ON 8 SCREENS"},       {"THE UNDERSTUDY", "TONIGHT AT 8"},
                                    {"WAX HALL OF FAME", "OVER 200 LIFELIKE LEGENDS"},   {"THE GARDEN", "TONIGHT 7:30 * CITY FIVE vs JERSEY"},
                                    {"GRAND ARCADE", "GAMES * PRIZES * OPEN LATE"},      {"JAZZ CELLAR", "SETS AT 9 AND 11"}};
    for (int i = 0; i < 16; i++)
      twShow[i] = gAtlas.add(500, 110, [&](Paint &p) {
        static const unsigned bg[] = {0xfaf4e0, 0x14142a, 0xfaf4e0, 0xc81a24}, fg[] = {0xc01420, 0xffe04a, 0x14142a, 0xffffff};
        int c = i == 13 ? 1 : i % 4;
        p.all(bg[c]);
        p.text(SH[i][0], i % 3 == 0 ? F_IMPACT : i % 3 == 1 ? F : F_ROCK, 62, 250, 68, fg[c], 470);
        p.text(SH[i][1], F_COND, 24, 250, 20, c == 1 || c == 3 ? 0xffffff : 0x202024, 460);
      });
    twTick[0] = gAtlas.add(2040, 44, [&](Paint &p) {
      p.all(0x080604);
      p.text("* SKATER GRINDS NINE-STAIR ON 47TH STREET, CROWD GOES WILD * HUDSON BRIDGE: HEAVY WESTBOUND, 25 MINUTES * PIGEONS DECLINE TO COMMENT *", F_COND,
             38, 1020, 22, 0xffa820, 2020);
    });
    twTick[1] = gAtlas.add(2040, 44, [&](Paint &p) {
      p.all(0x080604);
      p.text("* CABS SCARCE IN RAIN, SAYS EVERYONE * FIZZWELL UP 1 1/4 * TELESTAR DOWN 3/8 * CITY FIVE 98, JERSEY 97 IN OVERTIME * TOMORROW: SUNNY, HIGH 58 *",
             F_COND, 38, 1020, 22, 0xffa820, 2020);
    });
    auto carve = [&](const char *s, unsigned bg, unsigned hi) {
      return gAtlas.add(2040, 60, [&](Paint &p) {
        p.all(bg);
        p.text(s, F_COPPER, 44, 1021, 28, hi, 1980);
        p.text(s, F_COPPER, 44, 1020, 30, 0x3a342a, 1980);
      });
    };
    twCarve[0] =
        carve("NEITHER SNOW NOR RAIN NOR HEAT NOR GLOOM OF NIGHT STAYS THESE COURIERS FROM THE SWIFT COMPLETION OF THEIR APPOINTED ROUNDS", 0xc4b9a2, 0xe0d6c0);
    twCarve[1] = carve("THE CITY LIBRARY * MDCCCCXI * FOR ALL WHO WISH TO READ * FREE TO THE PEOPLE", 0xd2ccbe, 0xeae4d6);
    twCarve[2] = carve("HALLORAN & CO. * DRY GOODS * SINCE 1902 * EVERYTHING FOR EVERYBODY * HALLORAN & CO.", 0xa89878, 0xc8b898);
    auto name = [&](int i, const char *s, const char *f, unsigned bg, unsigned fg, bool clear) {
      twName[i] = gAtlas.add(1016, 130, [&](Paint &p) {
        if (!clear) {
          p.all(bg);
          p.frame(fg, 7, 4);
        }
        p.text(s, f, 104, 508, 65, fg, 960, 0, bg, clear ? 10 : 0);
      });
    };
    name(0, "HALLORAN'S", F_ROCK, 0x5a1418, 0xf5d890, false);
    name(1, "THE GARDEN", F_IMPACT, 0x14203a, 0xffffff, false);
    name(2, "BUS TERMINAL", F_HELV, 0x14305a, 0xffffff, false);
    name(3, "UNITED STATES POST OFFICE", F_COPPER, 0x3a3020, 0xc8a050, true);
    name(4, "CONVENTION CENTER", F_HELV, 0x101418, 0xe8f0f4, true);
    name(5, "THE BIGGEST STORE ON EARTH", F, 0x8a1a20, 0xfff0d0, false);
    name(6, "TICKETS", F_IMPACT, 0xd8101c, 0xffffff, false);
    name(7, "EMPIRE", F_COPPER, 0x2a2620, 0xe8d8a8, true);
    name(8, "MEGASTORE", F_IMPACT, 0xd8101c, 0xffffff, false);
    name(9, "MAIL TRUCKS ONLY", F_COND, 0xf5c518, 0x141414, false);
    for (int i = 0; i < 4; i++)
      twWin[i] = gAtlas.add(500, 250, [&](Paint &p) {
        static const unsigned a[] = {0x6a1a2a, 0x1a3a5a, 0x3a5a2a, 0x5a3a6a}, b[] = {0xf5d0a0, 0xe0f0ff, 0xf5e8a0, 0xffd8e8};
        wGrad(p, a[i], b[i], 0, 0, 500, 250);
        p.fill(0x3a2a1c, 0, 0, 500, 22);
        for (int m = 0; m < 4; m++) {
          float x = 70 + m * 118;
          unsigned c = hex(rgb(a[(i + m) & 3]) * (m & 1 ? 1.6f : 1.1f));
          p.fill(0xe8d8c0, x - 5, 22, 10, 60);
          p.poly(c, {{x - 34, 40}, {x + 34, 40}, {x + 18, 126}, {x + 26, 176}, {x - 26, 176}, {x - 18, 126}});
          p.line(c, x - 24, 168, x - 38, 118, 11);
          p.line(c, x + 24, 168, x + 42, 130, 11);
          p.disc(0xf0dcc0, x, 200, 13, 17);
          p.fill(0xf0dcc0, x - 5, 172, 10, 16);
        }
        p.text(i == 0 ? "FALL 2002" : i == 1 ? "COATS" : i == 2 ? "SALE 30% OFF" : "EVENING", F_COPPER, 24, 250, 234, 0xffffff, 300);
        for (int s = 0; s < 6; s++) p.disc(0xffffff, 40 + s * 84, 246, 26, 10, .5f);
      });
    for (int i = 0; i < 2; i++)
      twDoor[i] = gAtlas.add(500, 250, [&](Paint &p) {
        wGrad(p, i ? 0x7a4a1a : 0x8a3a1a, 0xffe0a0, 0, 0, 500, 250);
        for (int q = 0; q < 5; q++) {
          p.disc(0xfff4d0, 50 + q * 100, 214, 16);
          p.fill(0x5a1a14, q * 100.f, 0, 100, 44);
        }
        for (int d = 0; d < 6; d++) {
          float x = d * 83.3f;
          p.fill(0xb8862a, x, 0, 9, 250);
          p.fill(0xb8862a, x + 74, 0, 9, 250);
          p.fill(0xb8862a, x, 0, 83, 20);
          p.fill(0xb8862a, x, 192, 83, 10);
          p.fill(0xb8862a, x, 240, 83, 10);
          p.fill(0xf5d890, x + (d & 1 ? 14 : 62), 78, 7, 66);
        }
      });
    twWork[0] = gAtlas.add(246, 120, [&](Paint &p) {
      p.all(0xf0641a);
      p.frame(0x141414, 6, 4);
      p.text("RAMP CLOSED", F_COND, 42, 123, 78, 0x141414, 220);
      p.text("NO STUNTS", F_COND, 36, 123, 36, 0x141414, 210);
    });
    twWork[1] = gAtlas.add(246, 120, [&](Paint &p) {
      for (int i = -2; i < 9; i++) p.poly(i & 1 ? 0xf5c518 : 0x141414, {{i * 40.f, 0}, {i * 40.f + 40, 0}, {i * 40.f + 100, 120}, {i * 40.f + 60, 120}});
    });
    twWork[2] = gAtlas.add(246, 120, [&](Paint &p) {
      p.all(0xf5c518);
      p.frame(0x141414, 6, 4);
      p.text("CLEARANCE", F_COND, 40, 123, 82, 0x141414, 220);
      p.text("14 FT 0 IN", F_COND, 44, 123, 38, 0x141414, 220);
    });
    twWork[3] = gAtlas.add(246, 120, [&](Paint &p) {
      p.all(0x146a3a);
      p.text("ROOF PARKING", F_HELV, 30, 123, 84, 0xffffff, 226);
      p.poly(0xffffff, {{60, 30}, {150, 30}, {150, 16}, {190, 40}, {150, 64}, {150, 50}, {60, 50}});
    });
    twBus[0] = gAtlas.add(246, 120, [&](Paint &p) {
      p.all(0x14305a);
      p.text("GATES 1-34", F_HELV, 38, 123, 80, 0xffffff, 220);
      p.text("SUBURBS & POINTS WEST", F_HELV, 17, 123, 36, 0xf5c518, 226);
    });
    twBus[1] = gAtlas.add(246, 120, [&](Paint &p) {
      p.all(0x14305a);
      p.text("GATES 200-425", F_HELV, 32, 123, 80, 0xffffff, 226);
      p.text("NEW JERSEY VIA BRIDGE", F_HELV, 17, 123, 36, 0xf5c518, 226);
    });
    twBus[2] = gAtlas.add(246, 120, [&](Paint &p) {
      p.all(0x1a1a1e);
      for (int i = 0; i < 5; i++) {
        static const char *t[] = {"PARAMUS     5:15", "HACKENSACK  5:20", "WEEHAWKEN   5:25", "PASSAIC     5:40", "TEANECK     5:45"};
        p.text(t[i], F_VCR, 17, 10, 102 - i * 21, 0xffa820, 226, -1);
      }
    });
    twYear = gAtlas.add(500, 200, [&](Paint &p) { p.text("2003", F_IMPACT, 210, 250, 100, 0xffe8b0, 480, 0, 0x5a3a10, 22); });
    twClock = gAtlas.add(246, 246, [&](Paint &p) {
      p.disc(0x3a3020, 123, 123, 122);
      p.disc(0xf6f0dc, 123, 123, 110);
      static const char *n[] = {"XII", "I", "II", "III", "IIII", "V", "VI", "VII", "VIII", "IX", "X", "XI"};
      for (int i = 0; i < 12; i++) {
        float a = PI / 2 - TAU * i / 12;
        p.text(n[i], F_COPPER, 26, 123 + cosf(a) * 88, 123 + sinf(a) * 88, 0x1a1410, 60, 0, 0, 0, a - PI / 2);
      }
      p.line(0x1a1410, 123, 123, 123 + 46, 123 - 18, 9);
      p.line(0x1a1410, 123, 123, 123 + 66, 123 + 38, 6);
      p.disc(0x1a1410, 123, 123, 9);
    });
    twGate = gAtlas.add(246, 246, [&](Paint &p) {
      for (int i = 0; i < 16; i++) {
        p.fill(i & 1 ? 0x7a7e80 : 0x8e9294, 0, i * 15.4f, 246, 15.4f);
        p.fill(0x5a5e60, 0, i * 15.4f, 246, 2.5f);
      }
      p.text("NO PARKING", F_COND, 34, 123, 170, 0xc21d1d, 210);
      p.text("ACTIVE DRIVEWAY 24 HRS", F_COND, 20, 123, 136, 0xc21d1d, 220);
      for (int i = -1; i < 9; i++) p.poly(i & 1 ? 0xf5c518 : 0x1a1a1a, {{i * 34.f, 0}, {i * 34.f + 34, 0}, {i * 34.f + 54, 20}, {i * 34.f + 20, 20}});
    });
    twBag = gAtlas.add(500, 610, [&](Paint &p) {
      p.all(0x8a1a20);
      wGrad(p, 0x6a1016, 0xb0242c, 0, 0, 500, 610);
      p.ring(0xe8d8a8, 250, 560, 90, 12);
      p.fill(0xa01c24, 60, 0, 380, 540);
      p.poly(0x7a1218, {{440, 0}, {500, 30}, {500, 560}, {440, 540}});
      p.text("Halloran's", F_BRUSH, 110, 250, 330, 0xf5d890, 360);
      p.line(0xf5d890, 90, 262, 410, 262, 4);
      p.text("34TH STREET", F_COPPER, 38, 250, 220, 0xf5d890, 340);
      p.text("SHOP TILL 9", F_COPPER, 30, 250, 90, 0xf5d890, 320);
    });
    twFlag = gAtlas.add(120, 470, [&](Paint &p) {
      p.all(0x8a1a20);
      p.frame(0xe8d8a8, 5, 5);
      p.text("Halloran's", F_BRUSH, 76, 60, 235, 0xf5d890, 400, 0, 0, 0, PI / 2);
    });
    k = 12;
    Wd([&](Paint &p) {
      p.all(0xb8e02a);
      for (int i = 0; i < 40; i++) p.disc(0xa4cc1c, (i * 137) % 500, (i * 71) % 250, 16);
      p.text("GIZMO-BARN.COM", F, 62, 250, 176, 0x14142a, 470, 0, 0xffffff, 8);
      p.fill(0x14142a, 60, 56, 380, 62);
      p.text("STILL IN BUSINESS!", F_IMPACT, 46, 250, 86, 0xb8e02a, 350);
      p.text("SOMEHOW", F_COND, 24, 250, 30, 0x14142a, 300);
    });
    Wd([&](Paint &p) {
      wGrad(p, 0x0a1a4a, 0x2a5ac8, 0, 0, 500, 250);
      wCity(p, 0x081236, 0x9ab8ff, 0, 120, 33);
      wFace(p, 76, 120, .84f, 0xf0c8a8, 0xd8b060, 0xc02030);
      wFace(p, 424, 120, .84f, 0xa87048, 0x1a1210, 0x8a3030);
      p.poly(0xc02030, {{30, 0}, {124, 0}, {106, 56}, {46, 56}});
      p.poly(0x3a3f4a, {{376, 0}, {472, 0}, {452, 56}, {396, 56}});
      p.text("NEWS", F_HELV, 62, 250, 206, 0xffffff, 230);
      p.ring(0xffffff, 250, 126, 40, 7);
      p.text("9", F_IMPACT, 66, 250, 126, 0xffe04a, 60);
      p.text("FIRST. MOSTLY.", F_COND, 28, 250, 50, 0xffffff, 200);
    });
    Wd([&](Paint &p) {
      p.all(0xf58a1a);
      p.fill(0xffd84a, 0, 0, 500, 74);
      for (int i = 0; i < 2; i++) {
        float x = 96, y = 96 + i * 74;
        p.disc(0xe0a050, x, y, 84, 25);
        p.disc(0xb8381c, x, y + 11, 92, 15);
        for (int q = 0; q < 8; q++) p.line(0xf5e018, x - 72 + q * 19, y + 8, x - 62 + q * 19, y + 19, 5);
      }
      p.poly(0xf4f0e8, {{206, 40}, {250, 40}, {260, 150}, {196, 150}});
      p.poly(0xff9a50, {{204, 60}, {252, 60}, {258, 136}, {198, 136}});
      p.line(0xd8201a, 232, 140, 252, 206, 7);
      p.text("PAPAYA", F_ROCK, 60, 380, 186, 0x1a5a2a, 220);
      p.text("PALACE", F_ROCK, 60, 380, 126, 0x1a5a2a, 220);
      p.text("2 FRANKS + DRINK $1.95", F_COND, 32, 380, 38, 0x8a1a10, 230);
    });
    Wd([&](Paint &p) {
      wGrad(p, 0x20242a, 0x5a626c, 0, 0, 500, 250);
      p.fill(0xc0c4c8, 34, 66, 210, 46);
      p.fill(0x14181c, 60, 84, 100, 10);
      p.fill(0x30e060, 186, 82, 44, 14);
      p.disc(0xe8ecf0, 140, 172, 60);
      p.disc(0x9ab0d8, 140, 172, 46, -1, .7f);
      p.disc(0x5a626c, 140, 172, 11);
      p.text("GOLDFINCH", F_HELV, 44, 370, 196, 0xf5c518, 240);
      p.text("DVD $179", F_IMPACT, 74, 370, 120, 0xffffff, 240);
      p.text("THROW OUT YOUR TAPES", F_COND, 26, 370, 50, 0xf5c518, 236);
    });
    twPort = gAtlas.add(500, 250, [&](Paint &p) {
      p.all(0xe8ecee);
      for (int i = 0; i < 5; i++) p.fill(0x2a5a8a, 0, 26 + i * 7.f, 500, 3);
      p.text("SKATE EXPO '02", F_IMPACT, 74, 250, 176, 0x14305a, 470);
      p.text("BOARDS * BIKES * BOOTHS 1-900", F_COND, 32, 250, 110, 0xd8301f, 470);
      p.text("OCT 18 - 27  HALLS A B C", F_COND, 28, 250, 76, 0x14305a, 470);
    });
    twCup = gAtlas.add(500, 250, [&](Paint &p) {
      p.all(0xfaf6ea);
      p.fill(0xd8201a, 0, 0, 500, 40);
      p.fill(0xd8201a, 0, 214, 500, 36);
      for (int i = 0; i < 2; i++) {
        p.text("STEAMY'S", F_IMPACT, 62, 125 + i * 250, 146, 0xd8201a, 230);
        p.text("NOODLES", F_IMPACT, 40, 125 + i * 250, 82, 0x2a1408, 220);
      }
    });
    static const char *PO[8] = {"KNICKERBOCKER TRUST",  "ZEPHYR AIR LINES", "MERIDIAN JEWELERS", "THE COFFEE EXCHANGE",
                                "HALSTED & SONS SHOES", "CORTLAND CAMERA",  "BARTLEBY BOOKS",    "PENNINGTON'S OYSTER BAR"};
    for (int i = 0; i < 8; i++)
      twPosh[i] = gAtlas.add(500, 57, [&](Paint &p) { p.text(PO[i], i & 1 ? F_HELV : F_COPPER, 40, 250, 28, i % 3 ? 0xf0dca0 : 0xf4f0e8, 486); });
    Mesh g;
    MB m(&g);
    wCrown(m, true);
    wGlowMesh.upload(g);
  }
  // ---- Times Square: ten blocks around the crossing of Broadway and 7th Avenue ----
  enum WLotKind { WL_SIGN, WL_OLD, WL_OFFICE, WL_THEATER_N, WL_THEATER_S, WL_HOTEL, WL_CLOCK, WL_FINS, WL_CORNER };
  struct WLot {
    float x0, x1, f0, f1, ph, h, in;
    int st;
    unsigned col;
    int k;
  };  // f0..f1: share of the block's depth, north to south; ph: podium height, in: how far the tower stands back from it; st: see wStyle
  static const std::vector<WLot> &timesLots(int i, int n) {
    static const std::vector<WLot> a[10] = {{{392, 427, 0, 1, 31, 142, 4, 10, 0x9fb0b0, WL_SIGN},
                                             {364, 392, .45f, 1, 0, 21, 0, 0, 0, WL_THEATER_S},
                                             {340, 364, .45f, 1, 0, 19, 0, 0, 1, WL_THEATER_S},
                                             {314, 340, .45f, 1, 0, 22, 0, 0, 0, WL_THEATER_S},
                                             {298, 314, .45f, 1, 0, 34, 0, 1, 0xa89878, WL_OLD},
                                             {277, 298, 0, 1, 0, 62, 0, 0, 0x745044, WL_OLD},
                                             {350, 392, 0, .45f, 0, 48, 0, 7, 0x6a4a40, WL_OLD},
                                             {324, 350, 0, .45f, 0, 20, 0, 0, 1, WL_THEATER_N},
                                             {298, 324, 0, .45f, 0, 30, 0, 2, 0xc8c4b8, WL_OLD}},  // 42nd
                                            {{378, 427, 0, 1, 0, 118, 0, 1, 0xb8a888, WL_CLOCK},
                                             {348, 378, .5f, 1, 0, 20, 0, 0, 1, WL_THEATER_S},
                                             {318, 348, .5f, 1, 0, 22, 0, 0, 0, WL_THEATER_S},
                                             {292, 318, .5f, 1, 0, 58, 0, 0, 0x846454, WL_OLD},
                                             {346, 378, 0, .5f, 0, 21, 0, 0, 0, WL_THEATER_N},
                                             {314, 346, 0, .5f, 0, 19, 0, 0, 1, WL_THEATER_N},
                                             {292, 314, 0, .5f, 0, 26, 0, 7, 0x5a3a34, WL_OLD},
                                             {277, 292, 0, 1, 0, 40, 0, 0, 0x9a6a50, WL_OLD}},
                                            {{376, 427, 0, 1, 24, 176, 7, 13, 0x6a6e72, WL_FINS},
                                             {344, 370, .5f, 1, 0, 21, 0, 0, 0, WL_THEATER_S},
                                             {316, 344, .5f, 1, 0, 19, 0, 0, 1, WL_THEATER_S},
                                             {342, 370, 0, .5f, 0, 20, 0, 0, 1, WL_THEATER_N},
                                             {316, 342, 0, .5f, 0, 22, 0, 0, 0, WL_THEATER_N},
                                             {296, 316, 0, 1, 0, 86, 0, 3, 0xa89a80, WL_OLD},
                                             {277, 296, 0, 1, 0, 32, 0, 0, 0x7c5446, WL_OLD}},
                                            {{366, 427, 0, 1, 40, 152, 9, 4, 0xb4aca0, WL_HOTEL},
                                             {338, 366, .5f, 1, 0, 21, 0, 0, 1, WL_THEATER_S},
                                             {310, 338, .5f, 1, 0, 20, 0, 0, 0, WL_THEATER_S},
                                             {334, 366, 0, .5f, 0, 22, 0, 0, 0, WL_THEATER_N},
                                             {310, 334, 0, .5f, 0, 46, 0, 1, 0xa8967a, WL_OLD},
                                             {277, 310, 0, 1, 0, 72, 0, 0, 0x68483e, WL_OLD}},
                                            {{384, 427, 0, 1, 30, 168, 5, 15, 0x9ab4c0, WL_SIGN},
                                             {354, 384, .5f, 1, 0, 20, 0, 0, 0, WL_THEATER_S},
                                             {354, 384, 0, .5f, 0, 21, 0, 0, 1, WL_THEATER_N},
                                             {322, 354, 0, 1, 0, 78, 0, 2, 0xd0ccc0, WL_OLD},
                                             {296, 322, .5f, 1, 0, 19, 0, 0, 1, WL_THEATER_S},
                                             {296, 322, 0, .5f, 0, 28, 0, 0, 0x80594a, WL_OLD},
                                             {277, 296, 0, 1, 0, 44, 0, 7, 0x5e4038, WL_OLD}},
                                            {{440, 545, 0, 1, 34, 226, 8, 11, 0x8a7a60, WL_CORNER},
                                             {545, 572, .5f, 1, 0, 52, 0, 1, 0xb4a48a, WL_OLD},
                                             {545, 572, 0, .5f, 0, 21, 0, 0, 0, WL_THEATER_N},
                                             {572, 592, 0, 1, 0, 148, 0, 12, 0x9aa4a8, WL_OFFICE}},
                                            {{440, 530, 0, 1, 30, 196, 7, 15, 0x9ab4c0, WL_SIGN},
                                             {530, 560, .5f, 1, 0, 20, 0, 0, 0, WL_THEATER_S},
                                             {530, 560, 0, .5f, 0, 40, 0, 0, 0x765244, WL_OLD},
                                             {560, 590, 0, 1, 0, 128, 0, 3, 0xa8a090, WL_OFFICE}},
                                            {{440, 514, 0, 1, 27, 172, 6, 14, 0x7a9a88, WL_SIGN},
                                             {514, 546, .5f, 1, 0, 21, 0, 0, 1, WL_THEATER_S},
                                             {514, 546, 0, .5f, 0, 20, 0, 0, 0, WL_THEATER_N},
                                             {550, 589, 0, 1, 0, 168, 0, 5, 0xb0aca4, WL_OFFICE}},
                                            {{440, 506, 0, 1, 35, 182, 6, 10, 0x8aa4a4, WL_SIGN},
                                             {506, 536, .5f, 1, 0, 20, 0, 0, 0, WL_THEATER_S},
                                             {506, 536, 0, .5f, 0, 36, 0, 7, 0x6a463c, WL_OLD},
                                             {546, 588, 0, 1, 0, 198, 0, 13, 0x5a5e62, WL_OFFICE}},
                                            {{440, 500, 0, 1, 29, 150, 6, 12, 0xa8b0b4, WL_SIGN},
                                             {500, 530, .5f, 1, 0, 21, 0, 0, 1, WL_THEATER_S},
                                             {500, 530, 0, .5f, 0, 20, 0, 0, 0, WL_THEATER_N},
                                             {530, 548, 0, 1, 0, 56, 0, 0, 0x80584a, WL_OLD},
                                             {552, 590, 0, 1, 0, 184, 0, 3, 0xb4aa98, WL_OFFICE}}};
    return a[(i == A7 ? 5 : 0) + n - 42];
  }
  void theatre(const Poly &p, float side, float H, int show, int seed, bool stone, bool nr) {
    WWall w = wFace(p, {0, side});
    float W = w.w, c = W * .5f;
    Finish wall = stone ? S(0xc4b294, M_STONE, .8f, 0, .25f) : S(0x7c4c3e, M_BRICK, .9f, 0, .5f),
           trim = stone ? S(0xd8caa8, M_STONE, .7f, 0, .6f) : S(0xcabc9c, M_STONE, .8f, 0, .6f), back = S(0x5e463c, M_BRICK, .9f, 0, .5f);
    vec2 lo{1e9f, 1e9f}, hi{-1e9f, -1e9f};
    for (vec2 q : p) {
      lo = {std::min(lo.x, q.x), std::min(lo.y, q.y)};
      hi = {std::max(hi.x, q.x), std::max(hi.y, q.y)};
    }
    float mid = side > 0 ? lerp(lo.y, hi.y, .45f) : lerp(lo.y, hi.y, .55f);
    wMass(side > 0 ? wCut(p, lo.x, hi.x, mid, hi.y) : wCut(p, lo.x, hi.x, lo.y, mid), 0, H, wall, seed, nr);
    wMass(side > 0 ? wCut(p, lo.x, hi.x, lo.y, mid) : wCut(p, lo.x, hi.x, mid, hi.y), 0, H + 9, back, seed, nr);  // the fly tower stands behind the house
    wBelt(w, H - 1.6f, .5f, .35f, trim);
    wBelt(w, H - .5f, .5f, .8f, trim);
    wBelt(w, 6.9f, .45f, .3f, trim);
    MB m = wAt(w);
    Finish glass = S(0xffffff, M_WINDOW, .1f);
    float bay = W / 5, aw = bay * .62f, ah = H - 11.2f;
    for (int i = 0; i < 3; i++) {
      float x = c + (i - 1) * bay;
      if (nr)
        wArch(m, x, 8.2f, aw, ah, glass, trim, .28f, seed * 3.1f + i * 6.2f);
      else {
        m.st = trim;
        m.quad({x - aw * .6f, 8.2f, .02f}, {x + aw * .6f, 8.2f, .02f}, {x + aw * .6f, 8.2f + ah, .02f}, {x - aw * .6f, 8.2f + ah, .02f});
        m.st = glass;
        m.quadUV({x - aw * .5f, 8.2f, .06f}, {x + aw * .5f, 8.2f, .06f}, {x + aw * .5f, 8 + ah, .06f}, {x - aw * .5f, 8 + ah, .06f},
                 {seed * 3.1f, 8.2f, seed * 3.1f + aw, 8 + ah});
      }
    }
    if (nr) {
      m.st = trim;
      for (float x : {.45f, c - bay * 1.5f, c - bay * .5f, c + bay * .5f, c + bay * 1.5f, W - .45f}) {
        m.bbox({x - .42f, 7.3f, 0}, {x + .42f, 8.1f, .38f}, 16);
        m.bbox({x - .32f, 8.1f, 0}, {x + .32f, H - 2.4f, .26f}, 16);
        m.bbox({x - .45f, H - 2.4f, 0}, {x + .45f, H - 1.6f, .42f}, 16);
        m.ball({x, H - 2, .42f}, {.22f, .26f, .12f}, 8, 6);
      }
      int nd = (int)(W / .8f);
      for (int i = 0; i <= nd; i++) {
        float x = lerp(.3f, W - .3f, (float)i / nd);
        m.bbox({x - .13f, H - 1.05f, 0}, {x + .13f, H - .5f, .55f}, 16);
      }
      m.st = S(0xe8dcb8, M_STONE, .7f, 0, .8f);
      for (float x : {c - bay, c, c + bay}) {
        m.ball({x, 7.6f, .3f}, {.5f, .3f, .14f}, 10, 6);
      }
      for (float x : {W * .06f, W * .94f}) {
        m.st = S(0x2a2e30, M_METAL, .5f);
        m.bbox({x - .9f, 0, 0}, {x + .9f, 2.4f, .06f}, 16);
        m.st = S(0xffe0b0, M_GLOW, .5f, .12f);
        m.bbox({x - .16f, 2.75f, .05f}, {x + .16f, 3.05f, .25f}, 16);
      }
    }
    wMarquee(w, c, std::min(W * .62f, 17.f), show, nr);
    wBlade(w, (show & 1) ? W * .11f : W * .89f, 7.6f, H - 8.6f, 1.9f, twBlade[show % 7 == 4 ? 6 : show % 7], nr);
  }
  // A mid-block or avenue building without signs: windows, cornice, shops on the avenue side and a plain base with doors on the street.
  void oldBlock(const Poly &p, const WLot &l, int seed, float ave, bool nr) {
    wMass(p, 0, l.h, wStyle(l.st, l.col), seed, nr, WM_CORNICE | (l.h > 50 ? WM_PIERS : 0), 0xb8a888, {ave, 0, 0});
    wRoof(p, l.h, seed, nr, l.h < 64);
    Rng r(seed);
    bool shops = false;
    for (auto &w : wWalls(p)) {
      bool av = fabsf(w.n.x) > .9f;
      if (av && w.n.x * ave > 0 && ave != 0) {
        wShops(w, 0, w.w, seed, nr);
        wBelt(w, 4.3f, .4f, .3f, S(0xa89a80, M_STONE, .8f, 0, 1));
        shops = true;
      }
      if (av) continue;
      MB m = wAt(w);
      m.st = S(0x9a8c74, M_STONE, .8f, 0, .7f);
      m.quad({0, 0, .05f}, {w.w, 0, .05f}, {w.w, 4.1f, .05f}, {0, 4.1f, .05f});
      if (nr) {
        m.bbox({-.06f, 4.1f, 0}, {w.w + .06f, 4.5f, .26f}, 16);
        int n = std::max(2, (int)(w.w / 6));
        for (int i = 0; i < n; i++) {
          float x = (i + .5f) * w.w / n;
          int k = r.i(4);
          if (k == 0)
            rollGate(m, x - 1.7f, 0, 3.4f, 3.3f, twGate, r.i(8));
          else if (k == 1) {
            m.st = S(0x5a3a1c, M_WOOD, .6f);
            m.bbox({x - .75f, 0, .05f}, {x + .75f, 2.5f, .1f}, 16);
            m.st = S(0x2a5a3a, M_CLOTH, .9f);
            m.quad({x - 1.2f, 2.7f, 2.4f}, {x + 1.2f, 2.7f, 2.4f}, {x + 1.2f, 3.5f, .06f}, {x - 1.2f, 3.5f, .06f});
            m.quad({x - 1.2f, 2.4f, 2.4f}, {x + 1.2f, 2.4f, 2.4f}, {x + 1.2f, 2.7f, 2.4f}, {x - 1.2f, 2.7f, 2.4f});
          } else if (k == 2)
            steelDoor(m, x - .5f, 0);
          else
            barWindow(m, x - 1.1f, 1.1f, 2.2f, 1.9f, seed + i);
        }
      }
    }
    if (l.h < 90 && seed & 1) {
      WWall w = wFace(p, {ave * 1.2f, seed & 2 ? 1.f : -1.f});
      float W = std::min(w.w - 2, 16.f), H = W * .5f;
      w.o += w.n * -2.4f;
      if (W > 9) {
        MB m = wAt(w);
        m.st = S(0x3a3632, M_METAL, .6f, 0, .1f);
        int n = nr ? 5 : 2;
        for (int i = 0; i < n; i++) {
          float x = (w.w - W) * .5f + W * i / (n - 1);
          m.bbox({x - .12f, l.h, -.12f}, {x + .12f, l.h + 2.4f + H, .1f}, 8);
          if (nr) wBeam(m, {x, l.h, -4}, {x, l.h + H * .8f, 0}, .08f, .08f);
        }
        wBoard(w, (w.w - W) * .5f, l.h + 2.4f, W, H, twWide[seed & 15], .09f, nr, .5f, seed % 5 == 1 ? seed : -1);
      }
    }
    if (!shops && nr)
      for (auto &w : wWalls(p))
        if (fabsf(w.n.z) > .9f && w.w > 12 && r.chance(.5f)) wBlade(w, w.w * .8f, 6, std::min(13.f, l.h - 10), 1.7f, twBlade[4 + (seed & 1)], nr, 0x202024);
  }
  // Granite ledges, planters and a bar on the paving in front of a slab.
  void wPlaza(float x0, float x1, float z0, float z1, int seed) {
    padPoly(wRect(x0, x1, z0, z1), CURB + .012f, S(0x8a8680, M_PAVER, .85f), Finish(), 0);
    Finish gr = S(0x55504c, M_STONE, .5f, 0, 1), cap = S(0x6a6560, M_STONE, .35f, 0, 1);
    float L = z1 - z0;
    Rng r(seed);
    bool wide = x1 - x0 > 9;
    for (int i = 0; i < 3; i++) {
      float z = z0 + L * (.12f + i * .3f);
      if (i == 1) {
        ledge({x0 + 2, CURB, z}, {x0 + 3.2f, CURB + .45f, z + 9}, gr, SF_CONCRETE, "Plaza Ledge", cap, false);
        if (wide) {
          slab({x1 - 5.5f, CURB, z + 1}, {x1 - 2.5f, CURB + .2f, z + 8}, S(0xa39c92, M_STONE, .7f, 0, 1), SF_CONCRETE);
          for (float x : {x1 - 5.5f, x1 - 2.5f}) rail({{x, CURB + .2f, z + 1}, {x, CURB + .2f, z + 8}}, SF_CONCRETE, "Manual Pad");
        }
      } else {
        planter({x0 + 1.6f, CURB, z}, {x0 + 3.6f, CURB + .55f, z + 7}, "Planter Ledge", seed + i);
        tree(x0 + 2.6f, z + 2, 6, 0xc8941e, seed + i, false);
        if (wide) pipeRail({x1 - 3, CURB + .42f, z + .5f}, {x1 - 3, CURB + .42f, z + 6.5f}, .034f, S(0xb8bcc0, M_METAL, .3f, 0, .9f), "Plaza Bar", 3);
      }
    }
    bench(x0 + 1.2f, z0 + L * .36f, -PI / 2);
  }
  void timesLot(const Block &b, const Poly &in, const WLot &l, int seed, float ave, float sq, bool nr) {
    float D = b.z1 - b.z0 - 2 * WALK_ST, za = b.z0 + WALK_ST;
    Poly p = wCut(in, l.x0, l.x1, za + D * l.f0, za + D * l.f1);
    if (p.size() < 3) return;
    if (l.k == WL_THEATER_N || l.k == WL_THEATER_S) {
      theatre(p, l.k == WL_THEATER_S ? 1 : -1, l.h, seed, seed, l.col, nr);
      return;
    }
    if (l.k == WL_OLD) {
      oldBlock(p, l, seed, l.x0 < 300 || l.x1 > 600 ? ave : 0, nr);
      return;
    }
    if (l.k == WL_OFFICE) {  // avenue slab on a plaza
      Finish f = wStyle(l.st, l.col);
      wMass(p, 5.6f, l.h, f, seed, nr, WM_PIERS);
      Poly q = wIn(p, 2.2f);
      for (auto &w : wWalls(q)) {
        wGlass(w, 0, w.w, seed & 7, nr, 5.6f, 0x3a3e42, true);
      }
      if (nr) {
        solidPoly(q, 0, CURB + 5.7f, SF_CONCRETE);
        padPoly(p, CURB + 5.6f, S(0xd8d4c8, M_PLAIN, .8f, .04f), Finish(), 0);
        MB m = mb();
        for (auto &w : wWalls(p)) {
          int n = std::max(2, (int)(w.w / 6.4f));
          for (int i = 0; i < n; i++) {
            vec3 c = wPt(w, w.w * i / n + .4f, 0, -.4f);
            m.st = S(0x8a8c8e, M_METAL, .35f, 0, .6f);
            m.bbox({c.x - .35f, CURB, c.z - .35f}, {c.x + .35f, CURB + 5.6f, c.z + .35f});
            solidBox({c.x - .35f, 0, c.z - .35f}, {c.x + .35f, CURB + 5.6f, c.z + .35f}, SF_METAL);
          }
        }
        if (l.x1 < 600) wPlaza(l.x1 + .3f, 602.8f, za + 1, za + D - 1, seed);
      }
      wRoof(p, l.h, seed, nr);
      return;
    }
    // everything below looks onto the square: a podium wrapped in signs with a tower behind it
    Finish body = wStyle(l.st, l.col), base = l.st >= 10 ? S(0x4a4e52, M_STONE, .6f, 0, 1) : body;
    WWall f = wFace(p, {sq, 0}), nw = wFace(p, {0, -1}), sw = wFace(p, {0, 1});
    bool e = sq > 0;
    float gx = std::min(26.f, nw.w * .5f), top = l.ph;
    auto corner = [&](float y0, float y1, float len, int s) {
      wSigns(nw, e ? 0 : nw.w - len, e ? len : nw.w, y0, y1, s + 1, nr);
      wSigns(sw, e ? sw.w - len : 0, e ? sw.w : len, y0, y1, s + 2, nr);
    };                      // signs carry on around both corners
    if (l.k == WL_CLOCK) {  // the old theatre tower: a stepped pyramid with four clocks and a glass globe
      Finish st = S(0xb8a888, M_FACADE, .9f, 0, 1 / 8.f);
      vec2 c{402.5f, (b.z0 + b.z1) * .5f};
      wMass(p, 0, 44, st, seed, nr, WM_CORNICE | WM_PIERS, 0xb0a894, f.n);
      float hw[] = {21, 17.5f, 14, 10.5f, 7.5f, 5}, y[] = {44, 60, 72, 82, 91, 99, 106};
      for (int i = 0; i < 6; i++)
        wMass(wRect(c.x - hw[i], c.x + hw[i], c.y - hw[i], c.y + hw[i]), y[i], y[i + 1], st, seed + i, nr, WM_NOSOLID | (i < 5 ? WM_CORNICE : 0));
      MB m = mb();
      for (vec2 d : {vec2{1, 0}, vec2{-1, 0}, vec2{0, 1}, vec2{0, -1}}) {
        vec3 n{d.x, 0, d.y}, r = cross(vec3{0, 1, 0}, n), o = vec3{c.x, CURB + 91.6f, c.y} + n * 7.8f;
        decal(m, o - r * 3.3f, r * 6.6f, {0, 6.6f, 0}, twClock, .12f);
      }
      m.st = S(0xb09a60, M_METAL, .4f, 0, .7f);
      m.cyl({c.x, CURB + 106, c.y}, {c.x, CURB + 110, c.y}, 3.4f, 1.2f, 12);
      m.st = S(0xf5d8a0, M_GLOW, .3f, .14f);
      m.ball({c.x, CURB + 113, c.y}, {3, 3, 3}, 16, 10);
      m.st = S(0xb09a60, M_METAL, .4f, 0, .7f);
      if (nr)
        for (int i = 0; i < 6; i++) {
          std::vector<vec3> g;
          for (int k = 0; k <= 12; k++) {
            float a = PI * k / 12 - PI / 2, t = PI * i / 6;
            g.push_back({c.x + cosf(a) * cosf(t) * 3.05f, CURB + 113 + sinf(a) * 3.05f, c.y + cosf(a) * sinf(t) * 3.05f});
          }
          for (int k = 0; k < 12; k++)
            for (float s : {-1.f, 1.f})
              m.cyl({c.x + (g[k].x - c.x) * s, g[k].y, c.y + (g[k].z - c.y) * s}, {c.x + (g[k + 1].x - c.x) * s, g[k + 1].y, c.y + (g[k + 1].z - c.y) * s},
                    .07f, .07f, 4, false);
        }
      m.cyl({c.x, CURB + 116, c.y}, {c.x, CURB + 122, c.y}, .12f, .05f, 6);
      wShops(f, 0, f.w, seed, nr);
      wMarquee(f, f.w * .5f, 16, 14, nr);
      wSigns(f, 0, f.w, 7.5f, 30, seed, nr, 18);
      corner(7.5f, 26, 17, seed);
      for (const WWall *w : {&nw, &sw}) wGlass(*w, 0, w->w, seed & 7, nr);
      return;
    }
    wMass(p, 0, top, base, seed, nr, 0, 0xb0a894, seed & 1 ? f.n : vec3{0, 0, 0});
    Poly q = wIn(p, l.in);
    wMass(q, top, l.h, body, seed + 1, nr, WM_PIERS);
    wRoof(q, l.h, seed, nr);
    if (nr)
      for (auto &w : wWalls(p))
        if (fabsf(w.n.z) > .9f) wPiers(w, 4.3f, top, 6, .3f, .18f, S(0x3a3e42, M_METAL, .5f, 0, .5f));
    for (WWall w : {nw, sw}) {
      wGlass(w, 0, w.w, seed & 7, nr);
      w.o += w.n * .06f;
      bool l0 = e == (w.n.z < 0);
      wSkin(w, 5, top - 1, wStyle(5, 0x8a8c8e), seed + 3, l0 ? gx : 0, l0 ? w.w : w.w - gx);
    }
    if (seed & 1)
      wShops(f, 0, f.w, seed, nr);
    else
      wGlass(f, .3f, f.w - .3f, seed & 7, nr);
    if (l.k == WL_HOTEL) {  // one screen across the whole front, glass lifts running up the slab
      wBoard(f, 2, 7, f.w - 4, 17, twWide[0], .1f, nr, 1.2f, 3);
      wSigns(f, 1, f.w - 1, 25, top + 3, seed, nr, 18);
      corner(7, top, 22, seed);
      WWall t = wFace(q, {sq, 0});
      MB m = wAt(t);
      m.st = S(0x3a5a6a, M_CURTAIN, .1f, 0, 0);
      m.bbox({t.w * .5f - 4, top, 0}, {t.w * .5f + 4, l.h + 6, 2.4f}, 20);
      m.st = S(0xffe8c0, M_GLOW, .4f, .18f);
      for (int i = 0; i < 4; i++) m.bbox({t.w * .5f - 3.4f + i * 1.8f, top + 14 + i * 23.f, 2.4f}, {t.w * .5f - 2 + i * 1.8f, top + 17 + i * 23.f, 2.6f}, 16);
      wName(t, t.w * .5f, l.h - 12, 7, twName[7], .1f, 2.7f);
      wMarquee(f, f.w * .5f, 18, 3, nr);
      return;
    }
    if (l.k == WL_FINS) {
      MB m = mb();
      m.st = S(0xb8b4a8, M_STONE, .7f, 0, 1);
      for (auto &w : wWalls(q)) {
        MB g = wAt(w);
        g.st = m.st;
        for (float x : {0.f, w.w}) {
          float s = x > 0 ? -1.f : 1.f;
          g.bbox({std::min(x, x + s * 2.2f), top, 0}, {std::max(x, x + s * 2.2f), l.h, .7f}, 16);
          uint32_t v = g.vert({x, l.h, .7f}, {0, 0, 1}, {0, 0});
          g.vert({x + s * 7, l.h, .7f}, {0, 0, 1}, {7, 0});
          g.vert({x, l.h + 17, .7f}, {0, 0, 1}, {0, 17});
          if (s > 0)
            g.tri(v, v + 1, v + 2);
          else
            g.tri(v + 1, v, v + 2);
        }
      }
    }                        // four crown fins
    if (l.k == WL_CORNER) {  // the round video drum at Broadway and 43rd
      vec2 c{p[0].x, p[0].y};
      for (vec2 v : p)
        if (v.y < c.y + .1f && v.x < c.x) c = v;
      vec3 o{c.x + 5.5f, CURB, c.y + 4.5f};
      float R0 = 7.2f;
      if (nr) solid(SOL_CYL, o, {R0, 0, R0}, 0, 0, CURB + top + 6, CURB + top + 6, SF_CONCRETE);
      MB m = mb();
      m.st = S(0x2a2e32, M_METAL, .5f, 0, .3f);
      m.cyl({o.x, CURB, o.z}, {o.x, CURB + top + 6, o.z}, R0, R0, 28);
      m.st = wVideo(7, .34f);
      float a0 = PI * .62f, a1 = PI * 1.78f;
      patch(m, 26, 1, [&](float u, float v) {
        float a = lerp(a0, a1, u);
        return vec3{o.x + cosf(a) * (R0 + .15f), CURB + lerp(8, top + 5, v), o.z + sinf(a) * (R0 + .15f)};
      });
      m.st = S(0x40c0ff, M_GLOW, .4f, .15f);
      for (float y : {7.6f, top + 5.2f})
        patch(m, 26, 1, [&](float u, float v) {
          float a = lerp(a0, a1, u);
          return vec3{o.x + cosf(a) * (R0 + .2f), CURB + y + v * .3f, o.z + sinf(a) * (R0 + .2f)};
        });
      if (nr) wLamp(o + vec3{-11, 9, -9}, {.5f, .9f, 1.6f}, 26);
      wSigns(f, 6, f.w - 8, 7, top + 4, seed, nr);
      wSigns(sw, 0, 40, 6.5f, top, seed + 2, nr);
      wSigns(nw, nw.w - 40, nw.w - 13, 6.5f, top, seed + 1, nr);
      m.st = S(0xb0b4b8, M_METAL, .4f, 0, .7f);
      vec2 g{0, 0};
      for (vec2 v : q) g = g + v * (1.f / q.size());
      m.cyl({g.x, CURB + l.h, g.y}, {g.x, CURB + l.h + 62, g.y}, 1.1f, .2f, 8);
      for (int i = 0; i < 4; i++) m.cyl({g.x, CURB + l.h + 12 + i * 11.f, g.y}, {g.x, CURB + l.h + 13 + i * 11.f, g.y}, 1.7f - i * .3f, 1.7f - i * .3f, 8);
      m.st = S(0xff3020, M_GLOW, .4f, .3f);
      m.ball({g.x, CURB + l.h + 62.4f, g.y}, {.5f, .5f, .5f}, 8, 6);
      return;
    }
    int fk = 0;
    for (auto &w : wWalls(p))
      if (w.n.x * sq > .5f) {
        wSigns(w, 0, w.w, 6.6f, top + 5, seed + 40 * fk, nr, 16);
        if (w.w > 4 && w.w != f.w) wGlass(w, 0, w.w, (seed + (fk ? 2 : 4)) & 7, nr);
        fk++;
      }
    corner(6.6f, top, gx, seed);
    {
      static const unsigned nc[] = {0x30c0ff, 0xff3a90, 0xffb030, 0x60ff90};
      for (auto &w : wWalls(p))
        if (w.n.x * sq > .5f) {
          MB m = wAt(w);
          m.st = S(nc[(b.n + b.i) & 3], M_GLOW, .4f, .12f);
          for (float y : {4.55f, top + 5.4f}) m.bbox({0, y, 1.36f}, {w.w, y + .16f, 1.5f}, 16);
        }
    }
    if (nr)
      for (int i = 0; i < 4; i++) {
        static const vec3 lc[] = {{2.7f, 2.0f, 1.7f}, {1.2f, 1.8f, 3.0f}, {2.8f, 1.2f, 1.9f}, {2.7f, 2.3f, 1.2f}};
        wLamp(wPt(f, f.w * (.12f + .25f * i), 9.5f, 13), lc[(i + b.n) & 3], 34);
      }
    if (b.i == A7 && b.n == 44)
      for (auto &w : wWalls(p)) {
        MB z = wAt(w);
        z.st = S(0x0a0806, M_METAL, .5f, 0, .1f);
        z.bbox({-.5f, 4.7f, 0}, {w.w + .5f, 6.6f, .5f}, 16);
      }  // carries the second headline band
    if (b.n == (b.i == A8 ? 46 : 43)) wBoard(f, f.w * .5f - 9, 4.8f, 18, 2.3f, twName[8], .16f, nr, 1.9f);
    if (b.i == A7 && b.n == 45) {  // a giant paper cup of noodles steaming over the avenue
      vec3 c = wPt(f, f.w * .5f, top + 6.2f, -1.5f);
      MB m = mb();
      m.st = S(0x3a3e42, M_METAL, .5f);
      m.bbox({c.x - 4, CURB + top, c.z - 4}, {c.x + 4, c.y, c.z + 4}, 4);
      m.st = S(0xffffff, M_SIGN, .5f, .07f, 0);
      vec4 u = twCup;
      patch(
          m, 28, 1,
          [&](float a, float v) {
            float t = -a * TAU, R1 = lerp(3.3f, 4.5f, v);
            return vec3{c.x + cosf(t) * R1, c.y + v * 9, c.z + sinf(t) * R1};
          },
          u);
      m.st = S(0xf4e8d0, M_PLAIN, .6f, .03f);
      m.cyl({c.x, c.y + 8.9f, c.z}, {c.x, c.y + 9.3f, c.z}, 4.7f, 4.7f, 28);
      m.st = S(0xe0a850, M_PLAIN, .6f, .05f);
      m.cyl({c.x, c.y + 9.3f, c.z}, {c.x, c.y + 9.4f, c.z}, 4.1f, 4.1f, 24);
      if (nr)
        for (float x : {-1.6f, 1.6f}) emit.push_back({2, {c.x + x, c.y + 9.5f, c.z}});
    }
  }
  // The narrow tower between 7th Avenue and Broadway, its outline on the ground.
  static Poly tickerPoly() {
    for (auto &b : gMap.block)
      if (b.i == A7 && b.n == 42) return wCut(wLine(b.pad[0]), 458.5f, 520, 326, 380);
    return {};
  }
  void tickerTower(bool nr) {
    const float H = 108;
    Poly p = tickerPoly();
    Finish wall = S(0xcac8c0, M_STONE, .6f, 0, 1);
    wMass(p, 0, H, wall, 3, nr, WM_PLAINTOP);
    WWall n = wFace(p, {0, -1}), e = wFace(p, {1, 0}), s = wFace(p, {0, 1}), w = wFace(p, {-1, 0});
    MB m = wAt(n);
    float W = n.w;
    Finish rib = S(0x9aa0a4, M_METAL, .4f, 0, .7f);
    for (auto &q : wWalls(p)) {
      wGlass(q, .3f, q.w - .3f, (int)(q.w) & 7, nr, 5.6f, 0x9a9ea0);
      MB z = wAt(q);
      z.st = S(0x0a0806, M_METAL, .5f, 0, .1f);
      z.bbox({-.5f, 9.6f, 0}, {q.w + .5f, 12.2f, .5f}, 16);
      z.st = S(0xffc060, M_GLOW, .4f, .10f);
      for (float y : {9.45f, 12.2f}) z.bbox({-.55f, y, 0}, {q.w + .55f, y + .15f, .56f}, 16);
      if (!nr) {
        float L = 1.7f * 2040 / 44, t = std::min(1.f, q.w / L);
        vec4 u = twTick[0];
        u.z = lerp(u.x, u.z, t);
        decal(z, {0, 10, .52f}, {q.w, 0, 0}, {0, 1.7f, 0}, u, .3f);
      }
    }  // the running headlines: drawn live over the band when close (westLive), a still strip from afar
    float y = 14;
    int ch[] = {0, 5, 9, 12};
    float hh[] = {15, 13, 12.5f, 11.5f};
    for (int i = 0; i < 4; i++) {
      wBoard(n, .6f, y, W - 1.2f, hh[i], twWide[0], 0, nr, 1.f, ch[i]);
      y += hh[i] + .6f;
      if (i < 3) {
        wBoard(n, .6f, y, W - 1.2f, i == 1 ? 9 : 7, twWide[i == 0 ? 0 : i == 1 ? 6 : 10], .09f, nr, .8f);
        y += (i == 1 ? 9 : 7) + .6f;
      }
    }  // the stack on the prow
    for (const WWall *q : {&e, &w}) {
      wSigns(*q, 1, q->w - 1, 14, 58, 41 + (q == &w), nr, 14);
      wBoard(*q, q->w * .25f, 62, q->w * .5f, q->w * .5f, twTall[4 + (q == &w)], .08f, nr);
    }
    wSigns(s, 1, s.w - 1, 14, 50, 44, nr);
    if (nr)
      for (auto &q : wWalls(p)) wPiers(q, 12.4f, H, 5.5f, .22f, .25f, rib);
    for (auto &q : wWalls(p)) wBelt(q, H - 1, 2, .5f, S(0xe0dcd0, M_STONE, .6f, 0, 1));
    // roof: the year in lights, the pole and the ball waiting for midnight
    decal(m, {W * .5f - 9, H + 1.2f, -.6f}, {18, 0, 0}, {0, 7.2f, 0}, twYear, .22f);
    vec2 c{0, 0};
    for (vec2 v : p) c = c + v * (1.f / p.size());
    float zc = c.y - 8, Y = CURB + H;
    MB r = mb();
    r.st = S(0x6a6e70, M_METAL, .5f, 0, .5f);
    r.bbox({c.x - 6, Y, zc - 5}, {c.x + 6, Y + 5, zc + 6}, 4);
    r.st = S(0xd8dade, M_METAL, .3f, 0, .8f);
    r.cyl({c.x, Y + 5, zc}, {c.x, Y + 32, zc}, .34f, .16f, 10);
    if (nr)
      for (int i = 0; i < 4; i++) {
        float a = PI / 4 + i * PI / 2;
        vec3 o{c.x + cosf(a) * 4.6f, Y + 5, zc + sinf(a) * 4.6f};
        r.cyl(o, {c.x, Y + 22, zc}, .05f, .05f, 5, false);
      }
    r.st = S(0xfff4dc, M_GLOW, .25f, .22f);
    vec3 bc{c.x, Y + 28.5f, zc};
    r.ball(bc, {1.7f, 1.7f, 1.7f}, 14, 9);
    if (nr) {
      r.st = S(0xc8d8f0, M_METAL, .08f, .10f, 1);
      Rng g(9);
      for (int i = 0; i < 90; i++) {
        vec3 d = g.dir(), u = norm(cross(d, vec3{.2f, 1, .1f})), v = cross(d, u);
        vec3 o = bc + d * 1.78f;
        r.quad(o - u * .22f, o - v * .22f, o + u * .22f, o + v * .22f);
      }
    }
    if (nr) {
      for (float x : {-9.f, 0.f, 9.f}) wLamp(wPt(n, W * .5f + x, 8, 9), {1.5f, 1.3f, 1.35f}, 30);
      wLamp(wPt(e, e.w * .4f, 9, 8), {1.3f, .9f, .6f}, 28);
      wLamp(wPt(w, w.w * .5f, 9, 8), {.8f, 1, 1.5f}, 28);
    }
  }
  void timesIsland(const Poly &pad, int n, bool nr) {
    if (fabsf(polyArea(pad)) < 100) return;
    Poly in = wIn(pad, 1.3f);
    padPoly(in, CURB + .012f, S(0x86807a, M_PAVER, .85f), Finish(), 0);
    MB m = mb();
    Finish gr = S(0x55504c, M_STONE, .5f, 0, 1), cap = S(0x6a6560, M_STONE, .35f, 0, 1), pipe = S(0xe8eaec, M_METAL, .35f, 0, .3f);
    if (n == 43) {  // the half-price ticket booth: a white cabin inside a frame of pipes hung with banners
      float x0 = 453, x1 = 466, z0 = 262, z1 = 271, T = CURB + 8.4f;
      m.st = S(0xe4e2dc, M_CARPAINT, .4f);
      m.bbox({x0 + 1.5f, CURB, z0 + 2}, {x1 - 1.5f, CURB + 3.1f, z1 - 2}, 4);
      m.st = S(0x26282c, M_METAL, .5f);
      m.bbox({x0 + 1.2f, CURB + 3.1f, z0 + 1.6f}, {x1 - 1.2f, CURB + 3.3f, z1 - 1.6f});
      vec4 tk = twName[6], a4 = twWide[5];
      for (float s : {-1.f, 1.f}) {
        float z = s > 0 ? z1 : z0;
        vec3 r{s, 0, 0};
        decal(m, {s > 0 ? x0 : x1, T - 2.6f, z + s * .12f}, r * (x1 - x0), {0, 2.4f, 0}, tk, .10f);
        decal(m, {(x0 + x1) * .5f - s * 6, T - 5, z + s * .1f}, r * 3.8f, {0, 1.9f, 0}, a4, .05f);
        decal(m, {(x0 + x1) * .5f + s * 2.2f, T - 5, z + s * .1f}, r * 3.8f, {0, 1.9f, 0}, twWide[10], .05f);
      }
      for (float s : {-1.f, 1.f}) {
        float x = s > 0 ? x1 : x0;
        decal(m, {x + s * .1f, T - 6.4f, s > 0 ? z1 - 2.6f : z0 + 2.6f}, {0, 0, -s * 3.8f}, {0, 6.2f, 0}, twTall[s > 0 ? 4 : 6], .06f);
      }
      if (!nr) return;
      m.st = pipe;
      for (float x = x0; x <= x1 + .1f; x += (x1 - x0) / 4)
        for (float z : {z0, z1}) m.cyl({x, CURB, z}, {x, T, z}, .07f, .07f, 7, false);
      for (float y : {CURB + 3.6f, T - 2.7f, T}) {
        for (float z : {z0, z1}) m.cyl({x0, y, z}, {x1, y, z}, .06f, .06f, 6, false);
        for (float x : {x0, x1}) m.cyl({x, y, z0}, {x, y, z1}, .06f, .06f, 6, false);
      }
      for (int i = 0; i < 4; i++)
        for (float z : {z0, z1}) {
          float a = lerp(x0, x1, i / 4.f), b = lerp(x0, x1, (i + 1) / 4.f);
          m.cyl({a, CURB + (i & 1 ? 3.6f : .1f), z}, {b, CURB + (i & 1 ? .1f : 3.6f), z}, .045f, .045f, 5, false);
        }
      for (float x = x0; x <= x1 + .1f; x += (x1 - x0) / 4) m.cyl({x, T, z0}, {x, T, z1}, .05f, .05f, 5, false);
      solidBox({x0 + 1.4f, 0, z0 + 1.9f}, {x1 - 1.4f, CURB + 3.3f, z1 - 1.9f}, SF_METAL);
      for (float x : {x0, x1})
        for (float z : {z0, z1}) solid(SOL_CYL, {x, 0, z}, {.12f, 0, .12f}, 0, 0, T, T, SF_METAL, true);
      for (int i = 0; i < 6; i++) {
        float x = x0 + 2.3f + i * 1.7f;
        m.st = S(0xffe8b8, M_GLOW, .4f, .07f);
        m.bbox({x, CURB + 1.15f, z0 + 1.96f}, {x + 1.1f, CURB + 2.1f, z0 + 1.99f});
        m.st = S(0xb0b4b8, M_METAL, .3f, 0, .9f);
        m.bbox({x - .1f, CURB + 1.02f, z0 + 1.6f}, {x + 1.2f, CURB + 1.08f, z0 + 2.02f});
        m.st = S(0xd8101c, M_PLAIN, .5f);
        m.bbox({x - .05f, CURB + 2.2f, z0 + 1.93f}, {x + 1.15f, CURB + 2.6f, z0 + 2});
      }
      for (int i = 0; i < 3; i++)
        pipeRail({454.5f, CURB + .85f, 252.6f + i * 2.4f}, {463.5f, CURB + .85f, 252.6f + i * 2.4f}, .035f, S(0xc8ccd0, M_METAL, .25f, 0, .95f),
                 "Ticket Line Rail", 2.2f);
      for (vec3 q : {vec3{459, 6, 259}, vec3{459, 5, 274}}) wLamp(q, {1.6f, 1.25f, 1}, 15);
      ledge({452, CURB, 238}, {453.1f, CURB + .45f, 249}, gr, SF_CONCRETE, "Square Ledge", cap);
      ledge({457, CURB, 239.5f}, {464, CURB + .4f, 240.7f}, gr, SF_CONCRETE, "Square Ledge", cap, false);
      wSteps({462, CURB, 276.4f}, PI / 2, 3, .16f, .42f, 7, S(0xa49a8c, M_STONE, .7f, 0, 1));
      slab({455, CURB, 277.66f}, {469, CURB + .48f, 288}, S(0x9a9288, M_STONE, .7f, 0, 1), SF_CONCRETE);
      for (float x : {455.f, 469.f}) rail({{x, CURB + .485f, 277.7f}, {x, CURB + .485f, 288}}, SF_CONCRETE, "Square Stage");
      rail({{455, CURB + .485f, 288}, {469, CURB + .485f, 288}}, SF_CONCRETE, "Square Stage");
      ledge({459, CURB + .48f, 281}, {465, CURB + .9f, 282}, gr, SF_CONCRETE, "Stage Ledge", cap);
      planter({452, CURB, 278}, {453.6f, CURB + .5f, 287}, "Planter Ledge", 8);
      wFlag({462, CURB + .9f, 285.6f}, 13, 2);
      slab({461, CURB + .48f, 284.6f}, {463, CURB + .95f, 286.6f}, gr, SF_CONCRETE);
      bench(456.5f, 291.5f, 0);
      bench(466, 291.5f, 0);
      prop(PR_HOTDOG, {473.5f, CURB, 293}, PI / 2);
      prop(PR_NEWSBOX, {451, CURB, 293}, PI);
      prop(PR_PHONE, {451, CURB, 274}, PI);
    } else if (n == 44) {  // the Showman in bronze, ledges round his feet
      vec3 c{457, CURB, 207};
      Finish bz = S(0x7a6844, M_METAL, .5f, .012f, .35f);
      m.st = gr;
      m.bbox({c.x - 2.4f, CURB, c.z - 2.4f}, {c.x + 2.4f, CURB + .45f, c.z + 2.4f}, 4);
      m.st = S(0x8a7a70, M_STONE, .5f, 0, 1);
      m.bbox({c.x - 1.1f, CURB + .45f, c.z - 1.1f}, {c.x + 1.1f, CURB + 3, c.z + 1.1f}, 4);
      m.bbox({c.x - 1.3f, CURB + 3, c.z - 1.3f}, {c.x + 1.3f, CURB + 3.25f, c.z + 1.3f});
      if (!nr) return;
      wFigure(m, {c.x, CURB + 3.25f, c.z}, -PI / 2, 3.2f, bz, 1);
      m.cyl({c.x, CURB + 6.4f, c.z}, {c.x, CURB + 6.46f, c.z}, .36f, .36f, 14);
      m.cyl({c.x, CURB + 6.4f, c.z}, {c.x, CURB + 6.9f, c.z}, .22f, .24f, 12);
      m.st = S(0xe8d8a8, M_METAL, .4f, 0, .8f);
      m.bbox({c.x - .7f, CURB + 1.4f, c.z - 1.13f}, {c.x + .7f, CURB + 2.1f, c.z - 1.1f});
      solidBox({c.x - 2.4f, 0, c.z - 2.4f}, {c.x + 2.4f, CURB + .45f, c.z + 2.4f}, SF_CONCRETE);
      solidBox({c.x - 1.2f, 0, c.z - 1.2f}, {c.x + 1.2f, CURB + 3.2f, c.z + 1.2f}, SF_CONCRETE);
      std::vector<vec3> r;
      for (vec2 q : {vec2{-1, -1}, vec2{1, -1}, vec2{1, 1}, vec2{-1, 1}}) r.push_back({c.x + q.x * 2.4f, CURB + .455f, c.z + q.y * 2.4f});
      rail(r, SF_CONCRETE, "Showman Ledge", true);
      subway(451, 456.4f, 181, 183.2f);
      ledge({451.5f, CURB, 190}, {452.5f, CURB + .45f, 200}, gr, SF_CONCRETE, "Island Ledge", cap);
      pipeRail({456.5f, CURB + .4f, 192}, {456.5f, CURB + .4f, 199}, .034f, S(0xf2c21a, M_METAL, .35f), "Island Bar", 3, true);
      bench(456, 216, 0);
      bench(460, 188, PI / 2);
      prop(PR_NEWSBOX, {450, CURB, 219}, PI);
      wLamp({457, 5.6f, 201.5f}, {2.6f, 2.1f, 1.5f}, 13);
    }
  }
  void timesBlock(const Block &b, bool nr) {
    wStreet(b, nr);
    bool west = b.i == A8;
    float ave = west ? -1 : 1, sq = -ave;
    int k = 0;
    for (auto &pad : b.pad) {
      vec2 c{0, 0};
      for (vec2 v : pad) c = c + v * (1.f / pad.size());
      if (!west && c.x < bwayX(c.y)) {
        if (b.n == 42)
          tickerTower(nr);
        else
          timesIsland(pad, b.n, nr);
        continue;
      }
      Poly in = wLine(pad);
      if (in.size() < 3 || fabsf(polyArea(in)) < 200) continue;
      for (auto &l : timesLots(b.i, b.n)) timesLot(b, in, l, b.n * 9 + b.i * 5 + k++, ave, sq, nr);
    }
    if (nr && !west && b.n == 42) {
      planter({460, CURB, 318}, {468, CURB + .5f, 319.6f}, "Planter Ledge", 5);
      ledge({471, CURB, 318.2f}, {479, CURB + .45f, 319.4f}, S(0x55504c, M_STONE, .5f, 0, 1), SF_CONCRETE, "Tower Ledge", S(0x6a6560, M_STONE, .35f, 0, 1));
    }
    if (nr)
      for (float x : {b.x0 + 30, b.x0 + 104}) manhole(x, b.z1 + 2.6f, (b.n & 1) != 0);
  }
  // What moves or changes with the hour, drawn each frame on the main thread: the headline bands, and the floodlit top of the Empire State after dark.
  static void westLive(MB &b, vec3 eye) {
    static const Poly tower = tickerPoly(), bank = [] {
      for (auto &q : gMap.block)
        if (q.i == A7 && q.n == 44)
          for (auto &p : q.pad)
            if (fabsf(polyArea(p)) > 3000) return wCut(wLine(p), 440, 514, q.z0, q.z1);
      return Poly{};
    }();
    auto band = [&](const Poly &p, float y, float h, float out, vec4 uv, float speed) {
      float L = h * 2040 / 44, s = fmodf(gTime * speed, L);
      for (auto &w : wWalls(p)) {
        MB m = b;
        m.X = mat4();
        vec3 o = w.o + w.n * out + vec3{0, y, 0};
        for (float x = 0; x < w.w - .01f;) {
          float u = fmodf(s + x, L), n = std::min(w.w - x, L - u);
          decal(m, o + w.r * x, w.r * n, {0, h, 0}, {lerp(uv.x, uv.z, u / L), uv.y, lerp(uv.x, uv.z, (u + n) / L), uv.w}, .34f);
          x += n;
        }
        s = fmodf(s + w.w, L);
      }
    };
    if (len(eye - vec3{470, 0, 345}) < 420) band(tower, 10, 1.7f, .54f, twTick[0], 3.2f);
    if (len(eye - vec3{490, 0, 190}) < 320) {
      band(bank, 4.9f, 1.5f, .54f, twTick[1], 2.6f);
    }
    if (gEnv.lamps() && wGlowMesh.n) R.inst(&wGlowMesh, mTrans({WE_X, CURB, WE_Z}));
  }
  // ---- 34th Street: the store on Herald Square, the arena, the post office, the Empire State; and the bus terminal ----
  static constexpr float WE_X = 718, WE_Z = 1027.5f;  // axis of the Empire State
  // Stages of the tower: half width east-west, half depth, foot and head above the pavement.
  struct WStage {
    float hx, hz, y0, y1;
  };
  static const std::vector<WStage> &empireStages() {
    static const std::vector<WStage> s = {
        {61, 25, 0, 23.8f},         {51, 20.5f, 23.8f, 78.2f}, {44, 20.5f, 78.2f, 91.8f}, {36.5f, 20.5f, 91.8f, 112.2f}, {28.5f, 17.5f, 112.2f, 265.2f},
        {20, 20.5f, 112.2f, 278.8f}};
    return s;
  }
  // From the 72nd floor up, about the axis. glow: the shell of floodlight that is laid over it after dark, a little larger so it hides the stone.
  static void wCrown(MB &m, bool glow) {
    float g = glow ? .9f : 0;
    auto stone = [&](float e) { return glow ? S(0xf4e8cc, M_STONE, .8f, e, 1) : S(0xc6bca6, M_STONE, .85f, 0, 1); };
    auto metal = [&](float e) { return glow ? S(0xf8f0dc, M_METAL, .4f, e, .2f) : S(0xb8bcc0, M_METAL, .35f, 0, .8f); };
    auto tier = [&](float hx, float hz, float y0, float y1, float e) {
      m.st = stone(e);
      m.bbox({-hx - g, y0, -hz - g}, {hx + g, y1, hz + g}, 4);
      m.st = glow ? S(0xffd890, M_GLOW, .5f, .03f) : S(0x3a3e40, M_METAL, .4f, 0, .5f);
      for (int s = 0; s < 4; s++) {
        bool x = s & 1;
        float w = (x ? hz : hx) - 1.2f, o = (x ? hx : hz) + g + .04f, q = s & 2 ? -1.f : 1.f;
        int n = (int)(w * 2 / 2.4f);
        for (int i = 0; i < n; i++) {
          float c = -w + (i + .5f) * 2 * w / n;
          vec3 r = x ? vec3{0, 0, -q * .55f} : vec3{q * .55f, 0, 0}, p = x ? vec3{q * o, 0, c} : vec3{c, 0, q * o};
          m.quad(p - r + vec3{0, y0 + .8f, 0}, p + r + vec3{0, y0 + .8f, 0}, p + r + vec3{0, y1 - 1.6f, 0}, p - r + vec3{0, y1 - 1.6f, 0});
        }
      }
    };
    tier(25, 14.5f, 265.2f, 295.8f, .10f);
    tier(21, 17.5f, 278.8f, 303, .11f);
    tier(19, 11.5f, 295.8f, 317, .14f);
    tier(16, 14, 303, 317, .14f);
    m.st = metal(.12f);
    m.bbox({-20 - g, 317, -15 - g}, {20 + g, 318.6f, 15 + g});
    tier(9, 9, 318.6f, 329, .17f);  // the last of these carries the 86th floor deck
    m.st = metal(.16f);
    m.cyl({0, 329, 0}, {0, 366, 0}, 5.3f + g * .4f, 4.7f + g * .4f, 16, false);
    for (int i = 0; i < 4; i++) {
      float a = PI / 4 + i * PI / 2;
      vec3 d{cosf(a), 0, sinf(a)}, s{-d.z * .8f, 0, d.x * .8f};
      vec3 a0 = d * 9.4f + vec3{0, 329, 0}, a1 = d * 9 + vec3{0, 341, 0}, a2 = d * 6.4f + vec3{0, 353, 0}, b0 = d * 4 + vec3{0, 329, 0},
           b2 = d * 4 + vec3{0, 353, 0};
      for (float q : {-1.f, 1.f}) {
        m.quad(q > 0 ? b0 + s : a0 - s, q > 0 ? a0 + s : b0 - s, q > 0 ? a2 + s : b2 - s, q > 0 ? b2 + s : a2 - s);
      }
      m.quad(a0 + s, a0 - s, a1 - s, a1 + s);
      m.quad(a1 + s, a1 - s, a2 - s, a2 + s);
    }
    m.st = glow ? S(0xfff0c0, M_GLOW, .4f, .10f) : S(0x4a5458, M_WINDOW, .15f);
    for (int i = 0; i < 8; i++) {
      float a = TAU * (i + .5f) / 8;
      vec3 d{cosf(a), 0, sinf(a)}, s{-d.z * .7f, 0, d.x * .7f}, o = d * (5.35f + g * .4f);
      m.quad(o + s + vec3{0, 331, 0}, o - s + vec3{0, 331, 0}, d * (4.85f + g * .4f) - s + vec3{0, 362, 0}, d * (4.85f + g * .4f) + s + vec3{0, 362, 0});
    }
    m.st = metal(.2f);
    lathe(m, {0, 366, 0}, {0, 1, 0},
          {{5.6f + g * .4f, 0}, {5.6f + g * .4f, 2.2f}, {5.6f + g * .4f, 2.2f}, {4.6f, 3}, {4.6f, 6}, {4.6f, 6}, {3.7f, 7.4f}, {2.4f, 11}, {1.7f, 15}}, 16);
    if (glow) {
      m.st = S(0xff3020, M_GLOW, .4f, .5f);
      for (float y : {405.f, 443.4f}) m.ball({0, y, 0}, {.9f, .9f, .9f}, 8, 5);
      return;
    }
    m.st = S(0x9a9ea2, M_METAL, .45f, 0, .6f);
    m.cyl({0, 381, 0}, {0, 405, 0}, 1.35f, 1.1f, 10);
    m.cyl({0, 405, 0}, {0, 427, 0}, .75f, .55f, 8);
    m.cyl({0, 427, 0}, {0, 443, 0}, .28f, .1f, 6);
    for (float y : {386.f, 392.f, 399.f, 410.f, 418.f}) {
      float r = y < 404 ? 2.1f : 1.2f;
      m.cyl({0, y, 0}, {0, y + 1.2f, 0}, r, r, 10);
    }
  }
  inline static GpuMesh wGlowMesh;
  void empire(const Block &b, bool nr) {
    wStreet(b, nr);
    Poly in = wLine(b.pad[0]);
    Finish wall = wStyle(3, 0xc6bca6), stone = S(0xccc2ac, M_STONE, .85f, 0, 1);
    const float x = WE_X, z = WE_Z;
    int k = 0;
    for (auto &s : empireStages()) {
      Poly p = wRect(x - s.hx, x + s.hx, z - s.hz, z + s.hz);
      wMass(p, s.y0, s.y1, wall, 20 + k, nr, WM_PLAINTOP);
      if (nr) {
        for (auto &w : wWalls(p)) {
          wPiers(w, s.y0 ? s.y0 : 8, s.y1 - 1, 3.2f, .34f, .32f, stone);
          wBelt(w, s.y1 - 1.2f, 2.2f, .36f, stone);
        }
        if (k < 5)
          for (auto &w : wWalls(p)) {
            MB m = wAt(w);
            m.st = S(0xb0b6ba, M_METAL, .3f, 0, .9f);
            int n = (int)(w.w / 3.2f);
            for (int i = 0; i < n; i++) {
              float q = (i + .5f) * w.w / n;
              for (float d : {-.8f, .8f}) m.bbox({q + d - .05f, s.y0 ? s.y0 : 8, 0}, {q + d + .05f, s.y1 - 2, .12f}, 28);
            }
          }
      } else
        for (auto &w : wWalls(p)) wBelt(w, s.y1 - 1.2f, 2.2f, .36f, stone);
      k++;
    }
    {
      MB m = mb();
      m.X = mTrans({x, CURB, z});
      wCrown(m, false);
    }
    if (nr) solidBox({x - 25, 200, z - 14.5f}, {x + 25, CURB + 317, z + 14.5f}, SF_CONCRETE);
    // the base: tall granite entrance on Fifth, shops in chrome and black glass along the rest
    Poly base = wRect(x - 61, x + 61, z - 25, z + 25);
    for (auto &w : wWalls(base)) {
      bool fifth = w.n.x > .9f;
      MB m = wAt(w);
      m.st = S(0x2a2624, M_STONE, .35f, 0, 1);
      m.bbox({-.06f, 0, 0}, {w.w + .06f, .8f, .12f}, 16);
      if (fifth) {
        float c = w.w * .5f;
        wGlass(w, .4f, c - 9, 0, nr, 5, 0x4a4640, true);
        wGlass(w, c + 9, w.w - .4f, 5, nr, 5, 0x4a4640, true);
        m.st = stone;
        for (float q : {-8.2f, 8.2f}) m.bbox({c + q - .8f, 0, 0}, {c + q + .8f, 22, .7f}, 16);
        m.bbox({c - 9, 18, 0}, {c + 9, 23.6f, .55f}, 16);
        m.st = S(0x20262a, M_CURTAIN, .1f, 0, 1 / 8.f);
        m.quadUV({c - 7.4f, 0, .1f}, {c + 7.4f, 0, .1f}, {c + 7.4f, 18, .1f}, {c - 7.4f, 18, .1f}, {64, 0, 64 + 14.4f, 18});
        m.st = S(0xb8bcc0, M_METAL, .25f, 0, .95f);
        for (float q : {-4.4f, -1.5f, 1.5f, 4.4f}) m.bbox({c + q - .16f, 0, .1f}, {c + q + .16f, 18, .34f}, 16);
        wName(w, c, 19.2f, 2.6f, twName[7], .1f, .6f);
        m.st = S(0xffe0a8, M_GLOW, .4f, .12f);
        m.bbox({c - 6.5f, 3.6f, .12f}, {c + 6.5f, 3.9f, .5f}, 16);
        if (nr) wLamp(wPt(w, c, 4, 4), {1.7f, 1.3f, .8f}, 16);
      } else
        wGlass(w, .4f, w.w - .4f, (int)w.o.z & 7, nr, 5, 0x4a4640, true);
      wBelt(w, 5, .5f, .3f, stone);
      if (nr && !fifth && w.w > 60) {
        float c = w.w * .5f;
        m.st = S(0xb8bcc0, M_METAL, .25f, 0, .95f);
        m.bbox({c - 5, 4, 0}, {c + 5, 4.5f, 3.4f}, 16);
        m.st = S(0xffe8c0, M_GLOW, .4f, .10f);
        m.bbox({c - 4.6f, 3.94f, .3f}, {c + 4.6f, 3.99f, 3.1f});
        wLamp(wPt(w, c, 3.4f, 2), {1.4f, 1.1f, .7f}, 12);
      }
    }
    if (nr) {
      wFlag({779.9f, CURB, z - 12}, 14, 1);
      wFlag({779.9f, CURB, z + 12}, 14, 3);
      for (float q : {x - 40, x - 14, x + 14, x + 40})
        for (float s : {-1.f, 1.f}) wLamp({q, 30, z + s * 24}, {1.5f, 1.25f, .85f}, 34);
    }
    WLot l{0, 0, 0, 1, 0, 44, 0, 0, 0x745044, WL_OLD};
    oldBlock(wCut(in, 600, 643, 0, 2000), l, 71, -1, nr);
    l.h = 58;
    l.st = 1;
    l.col = 0xa89a80;
    oldBlock(wCut(in, 643.2f, 656.6f, 0, 2000), l, 72, 0, nr);
  }

  // ---- the department store that fills a whole block, and the little square in front of it ----
  void herald(const Block &b, bool nr) {
    wStreet(b, nr);
    Poly p = wLine(b.pad[0]);
    float xm = 512;
    Finish brick = wStyle(7, 0x8c6450), lime = wStyle(1, 0xc4bcaa);
    Poly corner = wCut(p, 588, 640, b.z1 - 20, b.z1), front = wCut(p, xm, 640, 0, 2000), back = wCut(p, 400, xm, 0, 2000);
    Poly f1 = wCut(front, 0, 587.6f, 0, 2000), f2 = wCut(front, 587.6f, 640, 0, b.z1 - 20.4f);
    wMass(f1, 0, 51, brick, 31, nr, WM_CORNICE | WM_PIERS, 0xd0c0a0);
    wMass(f2, 0, 51, brick, 32, nr, WM_CORNICE | WM_PIERS, 0xd0c0a0);
    wMass(back, 0, 71.4f, lime, 33, nr, WM_CORNICE | WM_PIERS, 0xd0c0a0);
    wMass(wIn(back, 7), 71.4f, 92, lime, 34, nr, WM_CORNICE, 0xd0c0a0);
    wRoof(wIn(back, 9), 92, 35, nr);
    wRoof(f1, 51, 36, nr, true);
    // the hold-out: a five-storey corner nobody would sell, wrapped in a picture of a shopping bag
    wMass(corner, nr ? 4.3f : 0, 19, S(0x745044, M_BRICK, .9f, 0, .5f), 37, nr, WM_NOSOLID);
    if (nr) solidPoly(corner, 0, CURB + 19, SF_CONCRETE);  // the shops below bring their own fronts and rooms
    for (auto &w : wWalls(corner))
      if (w.n.x > .5f || w.n.z > .5f) {
        wShops(w, 0, w.w, w.n.x > .5f ? 15 : 2, nr, w.n.x > .5f ? 1 : 2);
        wBoard(w, .5f, 5, w.w - 1, 15.5f, twBag, .06f, nr, .4f);
      }
    Finish stone = S(0xc4b490, M_STONE, .8f, 0, .8f);
    int k = 0;
    for (Poly *q : {&f1, &f2, &back})
      for (auto &w : wWalls(*q)) {
        bool inner = fabsf(w.n.x) > .9f && fabsf(w.o.x - xm) < 1;
        if (inner || (fabsf(w.o.x - 587.6f) < .6f && fabsf(w.n.x) > .9f && w.o.z > b.z1 - 21 - w.w)) continue;
        if (w.n.z > .5f && w.o.z < b.z1 - 12) continue;
        MB m = wAt(w);
        m.st = stone;
        m.quad({0, 0, .05f}, {w.w, 0, .05f}, {w.w, 8.4f, .05f}, {0, 8.4f, .05f});
        wBelt(w, 8.4f, .8f, .5f, stone);
        wBelt(w, 15.3f, .4f, .3f, stone);
        int n = std::max(1, (int)roundf(w.w / 7.6f));
        for (int i = 0; i < n; i++) {  // show windows under awnings
          float a = w.w * i / n + .7f, c = w.w * (i + 1) / n - .7f;
          decal(m, {a, .7f, .08f}, {c - a, 0, 0}, {0, 3.1f, 0}, twWin[(i + k) & 3], .09f);
          m.st = S(0x7a1218, M_CLOTH, .9f);
          m.quad({a - .2f, 3.9f, 1.7f}, {c + .2f, 3.9f, 1.7f}, {c + .2f, 5.1f, .06f}, {a - .2f, 5.1f, .06f});
          m.quad({a - .2f, 3.6f, 1.7f}, {c + .2f, 3.6f, 1.7f}, {c + .2f, 3.9f, 1.7f}, {a - .2f, 3.9f, 1.7f});
          if (!nr) continue;
          m.st = S(0x2a2420, M_STONE, .4f, 0, 1);
          m.bbox({a - .7f, 0, 0}, {c + .7f, .6f, .2f}, 16);
          m.st = S(0xb08a40, M_METAL, .3f, 0, .85f);
          for (float q : {a, (a + c) * .5f, c}) m.bbox({q - .05f, .6f, 0}, {q + .05f, 3.85f, .16f}, 16);
          m.bbox({a, 3.8f, 0}, {c, 3.95f, .16f}, 16);
          m.st = stone;
          m.bbox({a - .7f, .6f, 0}, {a - .1f, 8.4f, .3f}, 16);
          m.st = S(0xffffff, M_WINDOW, .1f);
          m.quadUV({a + .3f, 5.6f, .09f}, {c - .3f, 5.6f, .09f}, {c - .3f, 7.8f, .09f}, {a + .3f, 7.8f, .09f},
                   {(float)k * 9 + i * 6.2f, 5.6f, (float)k * 9 + i * 6.2f + c - a, 7.8f});
        }
        k++;
      }
    // grand entrance and the signs
    WWall e = wFace(f2, {1, 0});
    {
      MB m = wAt(e);
      float c = e.w * .5f;
      m.st = stone;
      m.bbox({c - 7, 0, 0}, {c + 7, 17, .7f}, 16);
      m.st = S(0xffe0a8, M_GLOW, .5f, .05f);
      m.quad({c - 4.8f, .1f, .74f}, {c + 4.8f, .1f, .74f}, {c + 4.8f, 5.5f, .74f}, {c - 4.8f, 5.5f, .74f});
      decal(m, {c - 4.6f, 0, .78f}, {9.2f, 0, 0}, {0, 4, 0}, twDoor[0], .08f);
      wBoard(e, c - 11, 5.8f, 22, 2.8f, twName[0], .14f, nr, 1.1f);
      if (nr) {
        for (float s : {-1.f, 1.f}) {
          wColumn(m, {c + s * 5.6f, 0, 1.4f}, .55f, 9, S(0xd4c6a4, M_STONE, .7f, 0, .6f));
          solid(SOL_CYL, wPt(e, c + s * 5.6f, 0, 1.4f), {.6f, 0, .6f}, 0, 0, 9, 9, SF_CONCRETE);
        }
        m.st = stone;
        m.bbox({c - 7, 9, 0}, {c + 7, 10.4f, 2.2f}, 16);
        decal(m, {c - 2, 11.4f, .74f}, {4, 0, 0}, {0, 4, 0}, twClock, .06f);
        wLamp(wPt(e, c, 5, 4), {1.8f, 1.4f, .9f}, 18);
      }
      for (int i = 0; i < 6; i++) {
        float x = e.w * (.06f + i * .176f);
        MB q = wAt(e);
        if (nr) {
          q.st = S(0xd8b050, M_METAL, .3f, 0, .8f);
          q.cyl({x, 27.6f, 0}, {x, 27.6f, 3.1f}, .06f, .05f, 6);
          q.ball({x, 27.6f, 3.15f}, {.12f, .12f, .12f}, 7, 5);
        }
        for (float s : {-1.f, 1.f}) decal(q, {x + s * .01f, 17.2f, s < 0 ? .35f : 2.95f}, {0, 0, s < 0 ? 2.6f : -2.6f}, {0, 10.2f, 0}, twFlag);
      }
    }
    WWall s = wFace(f1, {0, 1}), n = wFace(f1, {0, -1});
    wBoard(s, s.w * .5f - 26, 54, 52, 6.6f, twName[0], .16f, nr, .5f);
    wBoard(e, e.w * .5f - 15, 53.5f, 30, 3.9f, twName[5], .16f, nr, .5f);
    wBoard(n, n.w * .5f - 20, 54, 40, 5.1f, twName[5], .14f, nr, .5f);
    {
      MB m = wAt(s);
      decal(m, {s.w * .5f - 34, 46.3f, .3f}, {68, 0, 0}, {0, 2, 0}, twCarve[2]);
    }
    WWall bw = wFace(wIn(back, 7), {1, 0});
    wName(bw, bw.w * .5f, 80, 4.6f, twName[0], .15f);
    if (!nr) return;
    for (float q : {.2f, .5f, .8f}) {
      wLamp(wPt(s, s.w * q, 4, 3), {1.3f, 1, .65f}, 15);
      wLamp(wPt(n, n.w * q, 4, 3), {1.3f, 1, .65f}, 15);
    }
    manhole(530, 984, true);
    // the square: a wedge of paving between Broadway and the avenue with the bell ringers' clock
    MB m = mb();
    Finish gr = S(0x6a5c54, M_STONE, .5f, 0, 1), cap = S(0x82746a, M_STONE, .35f, 0, 1), bz = S(0x4a5a48, M_METAL, .5f, 0, .5f);
    vec3 c{603.4f, CURB, 858};
    m.st = gr;
    m.bbox({c.x - 1.6f, CURB, c.z - 1.6f}, {c.x + 1.6f, CURB + .5f, c.z + 1.6f}, 4);
    m.bbox({c.x - 1.1f, CURB + .5f, c.z - .9f}, {c.x + 1.1f, CURB + 4.6f, c.z + .9f}, 4);
    m.st = cap;
    m.bbox({c.x - 1.3f, CURB + 4.6f, c.z - 1.1f}, {c.x + 1.3f, CURB + 5, c.z + 1.1f});
    for (float q : {-1.f, 1.f}) decal(m, {c.x - q * .85f, CURB + 2.5f, c.z + q * .92f}, {q * 1.7f, 0, 0}, {0, 1.7f, 0}, twClock, .06f);
    m.st = bz;
    lathe(m, {c.x, CURB + 5.2f, c.z}, {0, 1, 0}, {{.62f, 0}, {.55f, .15f}, {.42f, .6f}, {.3f, .95f}, {.05f, 1.05f}}, 14);
    wFigure(m, {c.x - .95f, CURB + 5, c.z}, 0, 1.7f, bz, 1);
    wFigure(m, {c.x + .95f, CURB + 5, c.z}, PI, 1.7f, bz, 1);
    m.X = mat4();
    m.st = gr;
    m.bbox({c.x - .35f, CURB + 6.4f, c.z - .35f}, {c.x + .35f, CURB + 6.7f, c.z + .35f});
    wFigure(m, {c.x, CURB + 6.7f, c.z}, PI / 2, 2.4f, bz);
    solidBox({c.x - 1.6f, 0, c.z - 1.6f}, {c.x + 1.6f, CURB + .5f, c.z + 1.6f}, SF_CONCRETE);
    solidBox({c.x - 1.2f, 0, c.z - 1}, {c.x + 1.2f, CURB + 5, c.z + 1}, SF_CONCRETE);
    std::vector<vec3> r;
    for (vec2 q : {vec2{-1, -1}, vec2{1, -1}, vec2{1, 1}, vec2{-1, 1}}) r.push_back({c.x + q.x * 1.6f, CURB + .505f, c.z + q.y * 1.6f});
    rail(r, SF_CONCRETE, "Clock Ledge", true);
    ledge({602.6f, CURB, 866}, {603.6f, CURB + .45f, 876}, gr, SF_CONCRETE, "Herald Ledge", cap);
    bench(605.6f, 870, PI / 2);
    prop(PR_TREE_A, {602.6f, CURB, 847});
    prop(PR_TREE_B, {604.6f, CURB, 880});
    wLamp({603, 5, 860}, {1.1f, .95f, .7f}, 12);
  }

  // ---- the round arena behind its office slab ----
  void wOvalSolid(float x, float z, float a, float b, float y0, float y1) {
    const int N = 10;
    for (int i = 0; i < N; i++) {
      float t0 = PI * i / N, t1 = PI * (i + 1) / N, xa = x - cosf(t0) * a, xb = x - cosf(t1) * a, za = std::max(.4f, sinf(t0) * b),
            zb = std::max(.4f, sinf(t1) * b);
      solidPoly({{xa, z - za}, {xb, z - zb}, {xb, z + zb}, {xa, z + za}}, y0, y1, SF_CONCRETE);
    }
  }
  void arena(const Block &b, bool nr) {
    wStreet(b, nr);
    const float x = 327, z = 1027.5f, A = 44, B = 27.5f, H = 27;
    int seg = nr ? 64 : 32;
    Finish pan = S(0xc6b08c, M_STONE, .85f, 0, .7f), rib = S(0xd2be9c, M_STONE, .8f, 0, .4f);
    MB m = mb();
    auto ring = [&](float a, float bb, float y0, float y1, Finish f, float a2 = -1, float b2 = -1) {
      m.st = f;
      if (a2 < 0) {
        a2 = a;
        b2 = bb;
      }
      patch(m, seg, 1,
            [&](float u, float v) {
              float t = -u * TAU;
              return vec3{x + cosf(t) * lerp(a, a2, v), CURB + lerp(y0, y1, v), z + sinf(t) * lerp(bb, b2, v)};
            },
            {0, y0, (A + B) * PI, y1});
    };
    ring(A - 4, B - 4, 0, 6.5f, S(0x3a2a1c, M_CURTAIN, .1f, 0, 1 / 8.f));
    ring(A, B, 6.5f, 8.2f, S(0x5a5048, M_STONE, .6f, 0, 1), A + .5f, B + .5f);
    ring(A + .5f, B + .5f, 8.2f, 22.5f, pan);
    ring(A + .9f, B + .9f, 22.5f, 24.3f, S(0x4a3a2c, M_METAL, .5f, 0, .3f));
    ring(A + .5f, B + .5f, 24.3f, H, pan);
    m.st = S(0x8a8478, M_ROOF, .9f);
    patch(m, seg, 2, [&](float u, float v) {
      float t = -u * TAU, r = 1 - v;
      return vec3{x + cosf(t) * (A + .5f) * r, CURB + H - 3.4f * (1 - r * r), z + sinf(t) * (B + .5f) * r};
    });
    m.st = S(0x8a7a64, M_STONE, .8f, 0, 1);
    patch(m, seg, 1, [&](float u, float v) {
      float t = u * TAU, r = lerp(1, .905f, v);
      return vec3{x + cosf(t) * A * r, CURB + 6.5f, z + sinf(t) * B * (r - .05f * v)};
    });
    if (nr) {
      wOvalSolid(x, z, A - 4, B - 4, 0, CURB + 6.5f);
      wOvalSolid(x, z, A, B, CURB + 6.5f, CURB + H);
      m.st = rib;
      for (int i = 0; i < 56; i++) {
        float t = TAU * i / 56;
        vec3 d = norm(vec3{cosf(t) / A, 0, sinf(t) / B}), s{-d.z * .3f, 0, d.x * .3f}, o{x + cosf(t) * (A + .45f), CURB, z + sinf(t) * (B + .45f)};
        vec3 y0{0, 8.2f, 0}, y1{0, H + .4f, 0}, q = o + d * .55f;
        m.quad(q + s + y0, q - s + y0, q - s + y1, q + s + y1);
        m.quad(o + s + y0, q + s + y0, q + s + y1, o + s + y1);
        m.quad(q - s + y0, o - s + y0, o - s + y1, q - s + y1);
        m.quad(q + s + y1, q - s + y1, o - s + y1, o + s + y1);
      }
      for (int i = 0; i < 28; i++) {
        float t = TAU * (i + .5f) / 28;
        vec3 c{x + cosf(t) * (A - 1.4f), CURB, z + sinf(t) * (B - 1.4f)};
        m.st = S(0xa89a80, M_STONE, .8f, 0, .5f);
        m.cyl(c, c + vec3{0, 6.5f, 0}, .42f, .42f, 10, false);
        solid(SOL_CYL, c, {.45f, 0, .45f}, 0, 0, CURB + 6.5f, CURB + 6.5f, SF_CONCRETE);
        if (i % 2 == 0) {
          m.st = S(0xffe8c0, M_GLOW, .5f, .12f);
          vec3 l{x + cosf(t + .11f) * (A - 2.6f), CURB + 6.42f, z + sinf(t + .11f) * (B - 2.6f)};
          m.box(l, {.5f, .04f, .5f});
        }
      }
    }
    // screens on the drum toward both avenues, the marquee and the slab
    auto screen = [&](float t, float w, float y, float h, int ch, vec4 *uv) {
      vec3 n = norm(vec3{cosf(t) / A, 0, sinf(t) / B}), o{x + cosf(t) * (A + 1.2f), CURB, z + sinf(t) * (B + 1.2f)}, r = cross(vec3{0, 1, 0}, n);
      wBoard(wSide({o.x - r.x * w * .5f, o.z - r.z * w * .5f}, {o.x + r.x * w * .5f, o.z + r.z * w * .5f}), 0, y, w, h, uv ? *uv : twWide[0], .16f, nr, .9f,
             uv ? -1 : ch);
    };
    screen(0, 20, 13, 9, 4, nullptr);
    screen(PI, 20, 12, 9.5f, 8, nullptr);
    vec4 g = twName[1];
    screen(0, 22, 9.4f, 2.9f, 0, &g);
    screen(PI, 22, 8.6f, 2.9f, 0, &g);
    screen(PI * .5f, 26, 12, 3.4f, 0, &g);
    screen(-PI * .5f, 26, 12, 3.4f, 0, &g);
    vec4 t10 = twTall[10];
    screen(PI * .36f, 6.5f, 9, 13, 0, &t10);
    screen(-PI * .64f, 6.5f, 9, 13, 0, &t10);
    screen(PI * .64f, 6.5f, 9, 13, 0, &t10);
    screen(-PI * .36f, 6.5f, 9, 13, 0, &t10);
    Poly slab_ = wRect(400, 426, b.z0 + WALK_ST, b.z1 - WALK_ST);
    wMass(slab_, 6.8f, 126, wStyle(11, 0x5a4a3a), 51, nr, WM_PIERS);
    wMass(wRect(400, 426, b.z0 + 5.5f, b.z1 - 5.5f), 126, 131, S(0x3a342c, M_METAL, .5f), 52, nr, WM_PLAINTOP);
    Poly lob = wIn(slab_, 3);
    for (auto &w : wWalls(lob)) wGlass(w, 0, w.w, 5, nr, 6.8f, 0x4a4038, true);
    if (nr) {
      solidPoly(lob, 0, CURB + 7, SF_CONCRETE);
      for (auto &w : wWalls(slab_))
        for (int i = 0; i < 6; i++) {
          vec3 c = wPt(w, w.w * i / 6 + .5f, 0, -.5f);
          m.st = S(0xc8b898, M_STONE, .6f, 0, 1);
          m.bbox({c.x - .5f, CURB, c.z - .5f}, {c.x + .5f, CURB + 6.8f, c.z + .5f});
          solidBox({c.x - .5f, 0, c.z - .5f}, {c.x + .5f, CURB + 6.8f, c.z + .5f}, SF_CONCRETE);
        }
    }
    m.st = S(0xd8d0c0, M_PLAIN, .8f, .05f);
    m.quad({400, CURB + 6.79f, b.z0 + 5.5f}, {426, CURB + 6.79f, b.z0 + 5.5f}, {426, CURB + 6.79f, b.z1 - 5.5f}, {400, CURB + 6.79f, b.z1 - 5.5f});
    WWall av = wFace(slab_, {1, 0});
    wBoard(av, av.w * .5f - 13, 7.4f, 26, 3.4f, twName[1], .16f, nr, 2.2f);
    wBoard(av, av.w * .5f - 10, 11.4f, 20, 11, twWide[0], .2f, nr, 1.6f, 6);
    if (!nr) return;
    // the plaza between them: a terrace with stairs, ledges and bars, and a covered way at first-floor height
    const float T = CURB + .96f;
    Finish gt = S(0x9a9288, M_STONE, .7f, 0, 1), dk = S(0x55504c, M_STONE, .5f, 0, 1), dc = S(0x6a6560, M_STONE, .35f, 0, 1),
           ch = S(0xb8bcc0, M_METAL, .3f, 0, .9f);
    padPoly(wRect(368, 399.5f, b.z0 + 6, b.z1 - 6), CURB + .012f, S(0x8a8478, M_PAVER, .85f), Finish(), 0);
    slab({376, 0, 1016}, {394, T, 1039}, gt, SF_CONCRETE);
    padPoly(wRect(376, 394, 1016, 1039), T + .008f, S(0x86807a, M_PAVER, .85f), Finish(), 0);
    wSteps({385, CURB, 1041.1f}, -PI / 2, 6, .16f, .35f, 5, gt);
    wSteps({385, CURB, 1013.9f}, PI / 2, 6, .16f, .35f, 5, gt);
    for (float s : {-1.f, 1.f}) {
      float zf = 1027.5f + s * 13.9f, zh = 1027.5f + s * 11.3f;
      for (float q : {379.6f, 390.4f}) wHubba({q, CURB, zf}, {q, T, zh}, .3f, .42f, dk);
      rail({{385, T + .8f, zh - s * .3f}, {385, T + .8f, 1027.5f + s * 11.5f}, {385, CURB + .78f, zf}}, SF_METAL, "Garden Handrail");
      m.st = ch;
      m.cyl({385, T + .77f, zh - s * .3f}, {385, T + .77f, 1027.5f + s * 11.5f}, .035f, .035f, 8);
      m.cyl({385, T + .77f, 1027.5f + s * 11.5f}, {385, CURB + .75f, zf}, .035f, .035f, 8);
      m.cyl({385, T, zh - s * .2f}, {385, T + .77f, zh - s * .2f}, .03f, .03f, 6, false);
      m.cyl({385, CURB, zf - s * .1f}, {385, CURB + .75f, zf - s * .1f}, .03f, .03f, 6, false);
    }
    wSlope({370.5f, CURB, 1027.5f}, {376, T, 1027.5f}, 5, S(0x9a9288, M_SIDEWALK, .9f), gt, SF_CONCRETE, nr);
    ledge({378, T, 1021}, {379, T + .42f, 1034}, dk, SF_CONCRETE, "Garden Ledge", dc);
    ledge({391, T, 1021}, {392, T + .42f, 1034}, dk, SF_CONCRETE, "Garden Ledge", dc);
    pipeRail({385, T + .4f, 1022}, {385, T + .4f, 1033}, .036f, S(0xd8301f, M_METAL, .35f), "Garden Bar", 3, true);
    planter({372, CURB, 1044}, {382, CURB + .5f, 1046}, "Planter Ledge", 11);
    planter({388, CURB, 1009}, {398, CURB + .5f, 1011}, "Planter Ledge", 12);
    m.st = S(0x5a5048, M_METAL, .5f, 0, .3f);
    m.bbox({370.4f, CURB + 6.9f, 1022.5f}, {400, CURB + 7.4f, 1032.5f});
    m.st = S(0x9ab0b4, M_CURTAIN, .1f, 0, 2 / 8.f);
    m.bbox({370.4f, CURB + 7.4f, 1023}, {400, CURB + 10.6f, 1032}, 7);
    solidBox({370, CURB + 6.9f, 1022.5f}, {400, CURB + 10.7f, 1032.5f}, SF_CONCRETE);
    m.st = S(0xffe8c0, M_GLOW, .5f, .12f);
    for (float q = 373; q < 399; q += 4) m.bbox({q, CURB + 6.84f, 1027}, {q + 2, CURB + 6.89f, 1028});
    wLamp({385, 6, 1027}, {1.7f, 1.4f, 1}, 22);
    wLamp({433, 8, 1027}, {1.2f, 1.2f, 1.6f}, 24);
    wLamp({276, 8, 1027}, {1.2f, 1.1f, 1.5f}, 24);
    wLamp({385, 5, 1010}, {1.1f, 1, .8f}, 14);
    wLamp({385, 5, 1045}, {1.1f, 1, .8f}, 14);
  }

  // ---- the post office: twenty columns' worth of granite over a full-width flight of steps, and a truck run straight through the mail hall ----
  void postOffice(const Block &b, bool nr) {
    wStreet(b, nr);
    const float x0 = 101, xb = 229, z0 = b.z0 + 5.5f, z1 = b.z1 - 5.5f, zc = 1027.5f, F = 3.4f, H = 23, xs = 239.2f, gap = 4.9f, ceil = 9.4f;
    Finish gr = S(0xc8bca4, M_STONE, .85f, 0, .9f), lt = S(0xd6ccb6, M_STONE, .8f, 0, .7f), wall = S(0xc0b49c, M_STONE, .85f, 0, .6f);
    MB m = mb();
    Poly full = wRect(x0, xb, z0, z1);
    for (auto &w : wWalls(full)) {
      bool east = w.n.x > .9f, west = w.n.x < -.9f;
      MB q = wAt(w);
      q.st = wall;
      float c = w.w * .5f, g = gap + .1f, y0 = east ? F : 0;
      if (east || west) {
        q.quad({0, 0, 0}, {c - g, 0, 0}, {c - g, H, 0}, {0, H, 0});
        q.quad({c + g, 0, 0}, {w.w, 0, 0}, {w.w, H, 0}, {c + g, H, 0});
        q.quad({c - g, y0 + (east ? 6 : 5.2f), 0}, {c + g, y0 + (east ? 6 : 5.2f), 0}, {c + g, H, 0}, {c - g, H, 0});
      } else
        q.quad({0, 0, 0}, {w.w, 0, 0}, {w.w, H, 0}, {0, H, 0});
      wBelt(w, H - 3.6f, .5f, .4f, lt);
      wBelt(w, H - 1, 1, 1, lt);
      if (west) {
        q.st = gr;
        q.bbox({-.3f, 0, 0}, {c - g, 1.2f, .3f}, 16);
        q.bbox({c + g, 0, 0}, {w.w + .3f, 1.2f, .3f}, 16);
      } else
        wBelt(w, 0, 1.2f, .3f, gr);
      if (nr && !east) {
        int nd = (int)(w.w / 1.1f);
        q.st = lt;
        for (int i = 0; i <= nd; i++) {
          float a = lerp(.4f, w.w - .4f, (float)i / nd);
          q.bbox({a - .2f, H - 1.6f, 0}, {a + .2f, H - 1, .8f}, 24);
        }
      }
      if (east) continue;
      int n = west ? 9 : 22;
      float bw = w.w / n;
      for (int i = 0; i < n; i++) {
        float a = (i + .5f) * bw;
        if (west && fabsf(a - c) < g + 1.4f) continue;
        Finish glass = S(0xffffff, M_WINDOW, .1f);
        if (nr) {
          wArch(q, a, 7.6f, bw * .5f, 9.8f, glass, lt, .3f, i * 9.3f, 2);
          q.st = lt;
          q.bbox({a - bw * .5f - .45f, 1.2f, 0}, {a - bw * .5f + .45f, H - 3.6f, .36f}, 16);
          q.bbox({a - bw * .5f - .6f, H - 4.6f, 0}, {a - bw * .5f + .6f, H - 3.6f, .5f}, 16);
          if (west)
            rollGate(q, a - 1.9f, 0, 3.8f, 4.2f, twGate, i);
          else
            barWindow(q, a - 1.1f, 2.2f, 2.2f, 2.6f, i);
        } else {
          q.st = lt;
          q.quad({a - bw * .33f, 7.4f, .02f}, {a + bw * .33f, 7.4f, .02f}, {a + bw * .33f, 17.6f, .02f}, {a - bw * .33f, 17.6f, .02f});
          q.st = glass;
          q.quadUV({a - bw * .25f, 7.6f, .06f}, {a + bw * .25f, 7.6f, .06f}, {a + bw * .25f, 17, .06f}, {a - bw * .25f, 17, .06f},
                   {i * 9.3f, 7.6f, i * 9.3f + bw * .5f, 17});
        }
      }
    }
    padPoly(full, CURB + H, S(0x6a655c, M_ROOF, .9f), Finish(), 0);
    wMass(wRect(120, 205, z0 + 9, z1 - 9), H, H + 7, wStyle(1, 0xb8ac94), 5, nr);
    if (nr) {
      wBalustrade({x0, CURB + H, z0 - .2f}, {xb, CURB + H, z0 - .2f}, lt, 1.1f, false);
      wBalustrade({x0, CURB + H, z1 + .2f}, {xb, CURB + H, z1 + .2f}, lt, 1.1f, false);
    }
    // portico: pavilions at the ends, five pairs of columns, a wide middle bay
    m.st = gr;
    m.quad({xb, CURB + F, z1}, {xs, CURB + F, z1}, {xs, CURB + F, z0}, {xb, CURB + F, z0});
    m.quad({xb, 0, z1}, {xs, 0, z1}, {xs, CURB + F, z1}, {xb, CURB + F, z1});
    m.quad({xs, 0, z0}, {xb, 0, z0}, {xb, CURB + F, z0}, {xs, CURB + F, z0});
    for (float s : {-1.f, 1.f}) {
      float a = s < 0 ? z0 : z1 - 6, c = a + 6;
      Poly pv = wRect(xb, xs - .6f, a, c);
      for (auto &w : wWalls(pv)) {
        MB q = wAt(w);
        q.st = wall;
        q.quad({0, 0, 0}, {w.w, 0, 0}, {w.w, H, 0}, {0, H, 0});
        wBelt(w, H - 1, 1, 1, lt);
        wBelt(w, H - 3.6f, .5f, .4f, lt);
        if (nr && w.n.x > .9f) {
          wArch(q, w.w * .5f, F + 1, 2.4f, 8.5f, S(0x4a443a, M_STONE, .8f, 0, 1), lt, .35f, 0, 0);
          wFigure(q, {w.w * .5f, F + 1, .45f}, -PI / 2, 3.4f, S(0xd8d0bc, M_RUBBER, .8f));
        }
      }
      if (nr) solidBox({xb, 0, a}, {xs - .6f, CURB + H, c}, SF_CONCRETE);
    }
    m.st = lt;
    m.bbox({xb, CURB + 17.4f, z0 + 6}, {xs - .7f, CURB + H - .02f, z1 - 6}, 1);
    {
      WWall w = wSide({xs - .7f, z1 - 6}, {xs - .7f, z0 + 6});
      wBelt(w, H - 1, 1, 1, lt);
      wBelt(w, 17.4f, .4f, .25f, lt);
      MB q = wAt(w);
      decal(q, {.6f, 18.8f, .06f}, {w.w - 1.2f, 0, 0}, {0, 1.25f, 0}, twCarve[0]);
      if (nr) {
        int nd = (int)(w.w / 1.1f);
        q.st = lt;
        for (int i = 0; i <= nd; i++) {
          float a = w.w * i / nd;
          q.bbox({a - .2f, H - 1.6f, 0}, {a + .2f, H - 1, .8f}, 24);
        }
        wBalustrade({xs - 1, CURB + H, z0}, {xs - 1, CURB + H, z1}, lt, 1.1f, false);
      }
      wName(w, w.w * .5f, 20.4f, 1.3f, twName[3], .02f, .1f);
    }
    for (int i = 0; i < 5; i++)
      for (float s : {-1.f, 1.f}) {
        vec3 c{xs - 2, CURB + F, zc + s * (gap + 1 + i * 3.35f)};
        if (c.z < z0 + 6.4f || c.z > z1 - 6.4f) continue;
        if (nr) {
          wColumn(m, c, .74f, 14, lt, 16);
          solid(SOL_CYL, c, {.8f, 0, .8f}, 0, 0, CURB + 17.4f, CURB + 17.4f, SF_CONCRETE);
        } else {
          m.st = lt;
          m.cyl(c, c + vec3{0, 14, 0}, .8f, .72f, 8, false);
        }
      }
    if (nr) {
      MB q = wAt(wSide({xb, z1}, {xb, z0}));
      for (int i = 0; i < 4; i++)
        for (float s : {-1.f, 1.f}) {
          float a = (z1 - z0) * .5f + s * (gap + 2.8f + i * 3.35f);
          if (fabsf(a - 25) > 18) continue;
          wArch(q, a, F, 1.9f, 6.4f, S(0xffffff, M_WINDOW, .1f), lt, .2f, i * 12.4f, 1);
          m.st = S(0xffe0a8, M_GLOW, .5f, .16f);
          vec3 l{xb + 4.5f, CURB + 14.5f, zc + s * (gap + 2.8f + i * 3.35f)};
          m.ball(l, {.32f, .42f, .32f}, 10, 7);
          m.st = S(0x6a5a3a, M_METAL, .4f, 0, .7f);
          m.cyl(l, l + vec3{0, 2.9f, 0}, .03f, .03f, 5, false);
        }
    }
    // two flights with a landing between, cheek walls and bronze rails
    const int N = 10;
    const float rs = .17f, tr = .36f, land = 2.6f, xf = xs + 2 * N * tr + land;
    if (nr) {
      float w2 = (z1 - z0) * .5f;
      solidBox({xb, 0, z0}, {xs, CURB + F, z1}, SF_CONCRETE);
      solidBox({xs + N * tr, 0, z0}, {xs + N * tr + land, CURB + N * rs, z1}, SF_CONCRETE);
      m.st = gr;
      m.quad({xs + N * tr, CURB + N * rs, z1}, {xs + N * tr + land, CURB + N * rs, z1}, {xs + N * tr + land, CURB + N * rs, z0},
             {xs + N * tr, CURB + N * rs, z0});
      wSteps({xf, CURB, zc}, PI, N, rs, tr, w2 - .8f, gr);
      wSteps({xs + N * tr, CURB + N * rs, zc}, PI, N, rs, tr, w2 - .8f, gr);
      for (float s : {-1.f, 1.f}) {
        float zq = zc + s * (w2 - .4f);
        wHubba({xf, CURB, zq}, {xs + N * tr + land, CURB + N * rs, zq}, .4f, .5f, lt);
        wHubba({xs + N * tr, CURB + N * rs, zq}, {xs, CURB + F, zq}, .4f, .5f, lt);
        ledge({xs + N * tr, CURB + N * rs, zq - .4f}, {xs + N * tr + land, CURB + N * rs + .5f, zq + .4f}, lt, SF_CONCRETE, "Post Office Ledge", lt, false);
        float zr = zc + s * 12.5f;
        for (int f = 0; f < 2; f++) {
          vec3 a = f ? vec3{xs + N * tr, CURB + N * rs + .82f, zr} : vec3{xf, CURB + .82f, zr}, d{a.x - N * tr, a.y + N * rs, zr}, e{d.x - .5f, d.y, zr};
          m.st = S(0x8a6a34, M_METAL, .35f, 0, .8f);
          m.cyl(a - vec3{0, .035f, 0}, d - vec3{0, .035f, 0}, .036f, .036f, 8);
          m.cyl(d - vec3{0, .035f, 0}, e - vec3{0, .035f, 0}, .036f, .036f, 8);
          for (vec3 p : {a, lerp(a, d, .5f), d}) m.cyl({p.x, p.y - .95f, p.z}, {p.x, p.y - .04f, p.z}, .028f, .028f, 6, false);
          rail({e, d, a}, SF_METAL, "Post Office Handrail");
        }
      }
    } else {
      m.st = gr;
      float hy = N * rs, xa = xs + N * tr, xc = xa + land;
      m.quad({xf, CURB, z1}, {xf, CURB, z0}, {xc, CURB + hy, z0}, {xc, CURB + hy, z1});
      m.quad({xc, CURB + hy, z1}, {xc, CURB + hy, z0}, {xa, CURB + hy, z0}, {xa, CURB + hy, z1});
      m.quad({xa, CURB + hy, z1}, {xa, CURB + hy, z0}, {xs, CURB + F, z0}, {xs, CURB + F, z1});
      return;
    }
    // the mail run: in from 9th Avenue at street level, up a ramp through the sorting hall and out between the columns
    for (float s : {-1.f, 1.f}) {
      float a = s < 0 ? z0 : zc + gap, c = s < 0 ? zc - gap : z1;
      solidBox({x0, 0, a}, {xb, CURB + H, c}, SF_CONCRETE);
    }
    solidBox({x0, CURB + ceil, zc - gap}, {xb, CURB + H, zc + gap}, SF_CONCRETE);
    const float r0 = 150, r1 = 192;
    m.st = S(0x8a8680, M_SIDEWALK, .9f);
    m.quad({x0, CURB + .006f, zc + gap}, {r0, CURB + .006f, zc + gap}, {r0, CURB + .006f, zc - gap}, {x0, CURB + .006f, zc - gap});
    wSlope({r0, CURB, zc}, {r1, CURB + F, zc}, gap, S(0x7a766e, M_ASPHALT, .9f), gr, SF_ASPHALT, true);
    m.st = S(0x9a948a, M_SIDEWALK, .9f);
    m.quad({r1, CURB + F, zc + gap}, {xb, CURB + F, zc + gap}, {xb, CURB + F, zc - gap}, {r1, CURB + F, zc - gap});
    solidBox({r1, 0, zc - gap}, {xb, CURB + F, zc + gap}, SF_CONCRETE);
    for (float s : {-1.f, 1.f}) {
      float zq = zc + s * gap;
      WWall w = s < 0 ? wSide({x0, zq}, {xb, zq}) : wSide({xb, zq}, {x0, zq});
      MB q = wAt(w);
      q.st = S(0xa8b0a4, M_BRICK, .7f, 0, .5f);
      q.quad({0, 0, 0}, {w.w, 0, 0}, {w.w, ceil, 0}, {0, ceil, 0});
      Rng r(s > 0 ? 5 : 6);
      for (float x = 4; x < w.w - 4; x += 8) {
        float wx = s < 0 ? x0 + x : xb - x, fy = wx < r0 ? 0 : wx > r1 ? F : F * (wx - r0) / (r1 - r0);
        q.st = S(0x6a706a, M_METAL, .5f, 0, .3f);
        q.bbox({x - .2f, 0, 0}, {x + .2f, ceil, .3f}, 16);
        if (wx > r0 - 6 && wx < r1 + 4) continue;
        float hx = 2.9f;
        for (int j = 0; j < 4; j++) {
          q.st = S(0x7a8286, M_METAL, .5f, 0, .5f);
          q.bbox({x + .7f, fy + .3f + j * .65f, 0}, {x + .7f + hx * 1.9f, fy + .35f + j * .65f, .32f}, 16);
          for (int c = 0; c < 9; c++)
            if (r.chance(.8f)) {
              static const unsigned mc[] = {0xc8a468, 0xe8e4d8, 0xa87c44, 0x6a86a8, 0xd8c8a0};
              float e = x + .8f + c * .6f, h = r.r(.2f, .5f);
              q.st = S(mc[r.i(5)], M_PLAIN, .8f);
              q.bbox({e, fy + .35f + j * .65f, .04f}, {e + r.r(.3f, .52f), fy + .35f + j * .65f + h, .28f}, 20);
            }
        }
      }
      if (s > 0) {
        q.st = S(0x3a3e40, M_METAL, .5f, 0, .5f);
        q.cyl({3, 7.4f, .8f}, {w.w - 3, 7.4f, .8f}, .16f, .16f, 8, false);
        q.cyl({3, 7, .5f}, {w.w - 3, 7, .5f}, .09f, .09f, 6, false);
      }
    }
    m.st = S(0x8a8c88, M_PLAIN, .8f, .02f);
    m.quad({x0, CURB + ceil, zc - gap}, {xb, CURB + ceil, zc - gap}, {xb, CURB + ceil, zc + gap}, {x0, CURB + ceil, zc + gap});
    for (float x = x0 + 6; x < xb; x += 9) {
      m.st = S(0xf4fff0, M_GLOW, .5f, .26f);
      m.bbox({x, CURB + ceil - .5f, zc - .14f}, {x + 3, CURB + ceil - .42f, zc + .14f});
      m.st = S(0x5a5e60, M_METAL, .5f);
      m.bbox({x - .1f, CURB + ceil - .42f, zc - .3f}, {x + 3.1f, CURB + ceil - .3f, zc + .3f});
    }
    for (float x = x0 + 10; x < xb; x += 22) wLamp({x, CURB + ceil - 1.2f, zc}, {1.1f, 1.2f, 1}, 15);
    WWall w = wFace(full, {-1, 0});
    wBoard(w, w.w * .5f - 6, 5.6f, 12, 1.55f, twName[9], .06f, nr, .3f);
    wBoard(w, w.w * .5f - gap - 4.4f, 5.4f, 3, 1.5f, twWork[2], .05f, nr, .2f);
    {
      MB q = wAt(w);
      for (float s : {-1.f, 1.f}) {
        q.st = S(0xf5c518, M_METAL, .5f);
        q.cyl({w.w * .5f + s * (gap - .3f), 0, .4f}, {w.w * .5f + s * (gap - .3f), 1.1f, .4f}, .13f, .13f, 10);
      }
    }
    for (float s : {-1.f, 1.f}) solid(SOL_CYL, {x0 - .4f, 0, zc + s * (gap - .3f)}, {.15f, 0, .15f}, 0, 0, 1.2f, 1.2f, SF_METAL, true);
    wLamp({x0 - 4, 6, zc}, {1.3f, 1, .6f}, 14);
    for (float s : {-15.f, 0.f, 15.f}) wLamp({xb + 6, CURB + 13, zc + s}, {1.6f, 1.25f, .8f}, 20);
    prop(PR_MAILBOX, {253, CURB, z0 + 4}, 0);
    prop(PR_MAILBOX, {253, CURB, z0 + 5}, 0);
    prop(PR_MAILBOX, {253, CURB, z1 - 4}, 0);
    wFlag({252.4f, CURB, z0 + 1}, 15, 4);
    wFlag({252.4f, CURB, z1 - 1}, 15, 5);
  }

  // ---- the bus terminal: two wings joined over 41st Street, steel X-trusses, a ramp up to rooftop parking and a gap to jump between the roofs ----
  void wTruss(const WWall &w, float x0, float x1, float y0, float y1, float bay, bool nr, float out = .9f) {
    MB m = wAt(w);
    m.st = S(0x6a4a34, M_METAL, .55f, 0, .15f);
    int n = std::max(1, (int)roundf((x1 - x0) / bay));
    float bw = (x1 - x0) / n;
    for (float y : {y0, y1}) m.bbox({x0 - .3f, y - .4f, out - .35f}, {x1 + .3f, y + .4f, out + .35f});
    for (int i = 0; i < n; i++) {
      float a = x0 + i * bw;
      wBeam(m, {a + .2f, y0, out}, {a + bw - .2f, y1, out}, .26f, .34f);
      wBeam(m, {a + bw - .2f, y0, out + .02f}, {a + .2f, y1, out + .02f}, .26f, .34f);
    }
    for (int i = 0; i <= n; i++) {
      float a = x0 + i * bw;
      m.bbox({a - .28f, y0, out - .3f}, {a + .28f, y1, out + .3f}, 12);
      if (nr)
        for (float y : {y0, y1}) m.bbox({a - .7f, y - .75f, out + .34f}, {a + .7f, y + .75f, out + .42f}, 16);
    }
    if (nr)
      for (int i = 0; i < n; i++) {
        float a = x0 + (i + .5f) * bw, y = (y0 + y1) * .5f;
        m.bbox({a - .6f, y - .6f, out + .34f}, {a + .6f, y + .6f, out + .44f}, 16);
      }
  }
  void wCoach(vec3 p, float yaw, unsigned stripe) {  // a motor coach laid up for the night, nose along +x
    MB m = mb();
    m.X = mAt(p, yaw);
    m.st = S(0xd8dadc, M_CARPAINT, .35f);
    m.bbox({-5.9f, .42f, -1.27f}, {5.9f, 3.05f, 1.27f}, 0);
    m.st = S(0xc8cacc, M_CARPAINT, .4f);
    m.bbox({-5.7f, 3.05f, -1.12f}, {5.6f, 3.28f, 1.12f});
    m.st = S(stripe, M_CARPAINT, .4f);
    for (float s : {-1.f, 1.f}) {
      m.bbox({-5.92f, .95f, s * 1.28f - .01f}, {5.92f, 1.32f, s * 1.28f + .01f});
      m.st = S(0x1a2024, M_CARPAINT, .1f);
      m.bbox({-5.3f, 1.55f, s * 1.285f - .01f}, {5.5f, 2.75f, s * 1.285f + .01f});
      m.st = S(0x9a9ea0, M_METAL, .4f, 0, .7f);
      for (int i = 0; i < 7; i++) m.bbox({-5.3f + i * 1.8f - .03f, 1.55f, s * 1.3f - .012f}, {-5.3f + i * 1.8f + .03f, 2.75f, s * 1.3f + .012f});
      m.st = S(stripe, M_CARPAINT, .4f);
    }
    m.st = S(0x1a2024, M_CARPAINT, .1f);
    m.bbox({5.88f, 1.35f, -1.15f}, {5.93f, 2.8f, 1.15f});
    m.bbox({-5.93f, 1.9f, -.9f}, {-5.88f, 2.7f, .9f});
    m.st = S(0x202224, M_RUBBER, .9f);
    for (float x : {-3.6f, -2.5f, 3.9f})
      for (float s : {-1.f, 1.f}) m.cyl({x, .5f, s * 1.0f}, {x, .5f, s * 1.29f}, .5f, .5f, 14);
    for (float s : {-.95f, .95f}) {
      m.st = S(0xfff4d8, M_GLOW, .3f, .02f);
      m.bbox({5.9f, .8f, s - .18f}, {5.94f, 1.02f, s + .18f});
      m.st = S(0xb01810, M_PLAIN, .4f);
      m.bbox({-5.94f, .9f, s - .14f}, {-5.9f, 1.3f, s + .14f});
    }
    decal(m, {5.95f, 2.82f, .9f}, {0, 0, -1.8f}, {0, .2f, 0}, twBus[2], .1f);
    solid(SOL_BOX, p, {5.9f, 0, 1.27f}, yaw, p.y, p.y + 3.28f, p.y + 3.28f, SF_METAL);
  }
  void busTerminal(const Block &b, bool nr) {
    wStreet(b, nr);
    const float R1 = 13.4f, RN = 12.2f, L2 = 6.7f, zN0 = 394.5f, zN1 = 449.5f, zS0 = 462.5f, zS1 = 520.5f, x0 = 101, x1 = 251;
    MB m = mb();
    Finish conc = S(0x8e8a82, M_STONE, .85f, 0, 1), deck = S(0x7a7874, M_ASPHALT, .9f), louv = S(0x4a4640, M_CORRUGATE, .6f),
           side = S(0x7a756c, M_STONE, .85f, 0, .8f);
    auto parapet = [&](vec3 a, vec3 c) {
      vec3 d = norm(c - a), s = vec3{-d.z, 0, d.x} * .15f;
      m.st = conc;
      vec3 u{0, .95f, 0};
      m.quad(a + s, c + s, c + s + u, a + s + u);
      m.quad(c - s, a - s, a - s + u, c - s + u);
      m.quad(a + s + u, c + s + u, c - s + u, a - s + u);
      m.quad(a - s, a + s, a + s + u, a - s + u);
      m.quad(c + s, c - s, c - s + u, c + s + u);
      if (nr) {
        float L = len(flat(c - a));
        solid(SOL_BOX, (a + c) * .5f, {L * .5f, 0, .15f}, atan2f(d.z, d.x), std::min(a.y, c.y) - .3f, std::max(a.y, c.y) + .95f, std::max(a.y, c.y) + .95f,
              SF_CONCRETE, true);
        if (fabsf(a.y - c.y) < .1f) rail({a + u, c + u}, SF_CONCRETE, "Roof Parapet");
      }
    };
    auto stalls = [&](float xa, float xb, float z, float d, float y) {
      if (nr)
        for (float x = xa; x <= xb; x += 2.7f) line(x, z, x, z + d, .1f, 0xe8e4d8, y + .02f);
    };
    auto post = [&](float x, float z, float y) {
      if (!nr) return;
      m.st = S(0x5a5e60, M_METAL, .5f, 0, .4f);
      m.cyl({x, y, z}, {x, y + 6, z}, .09f, .06f, 8);
      m.st = S(0xffe0a8, M_GLOW, .5f, .3f);
      m.bbox({x - .7f, y + 5.95f, z - .16f}, {x + .7f, y + 6.05f, z + .16f});
      solid(SOL_CYL, {x, 0, z}, {.12f, 0, .12f}, 0, y, y + 6, y + 6, SF_METAL, true);
      wLamp({x, y + 5.4f, z}, {1.5f, 1.2f, .8f}, 18);
    };
    if (b.n == 41) {  // north wing: concourse below, buses in the middle, parking on top
      Poly lo = wRect(x0, x1, zN0, 444.5f), up = wRect(x0, x1, zN0, zN1);
      wMass(up, L2 - .4f, RN, louv, 0, nr, WM_PLAINTOP | WM_NOSOLID);
      m.st = side;
      m.quad({x0, CURB + L2 - .4f, 444.5f}, {x1, CURB + L2 - .4f, 444.5f}, {x1, CURB + L2 - .4f, zN1}, {x0, CURB + L2 - .4f, zN1});
      padPoly(up, CURB + RN + .01f, deck, Finish(), 0);
      if (nr) {
        solidPoly(lo, 0, CURB + RN, SF_ASPHALT);
        solidBox({x0, CURB + L2 - .4f, 444}, {x1, CURB + RN, zN1}, SF_ASPHALT);
      }
      for (auto &w : wWalls(lo)) {
        MB q = wAt(w);
        q.st = side;
        q.quad({0, 0, 0}, {w.w, 0, 0}, {w.w, L2, 0}, {0, L2, 0});
        bool south = w.n.z > .5f;
        if (!south) wGlass(w, 1, w.w - 1, 2, nr, 4.4f);
        if (south && nr) {
          for (int i = 0; i < 12; i++) {
            float a = 5 + i * 12.f;
            if (i % 3 == 1)
              rollGate(q, a, 0, 7, 4.6f, twGate, i);
            else {
              q.st = S(0x0c0d0e, M_PLAIN, .9f);
              q.quad({a, 0, .04f}, {a + 7, 0, .04f}, {a + 7, 4.6f, .04f}, {a, 4.6f, .04f});
              q.st = S(0xf5c518, M_METAL, .5f);
              for (float e : {a - .15f, a + 7}) q.bbox({e, 0, 0}, {e + .15f, 4.7f, .2f}, 16);
              q.bbox({a - .15f, 4.6f, 0}, {a + 7.15f, 4.8f, .2f}, 16);
              float c = a + 3.5f;
              q.st = S(0xd4d6d8, M_CARPAINT, .35f);
              q.bbox({c - 1.27f, .4f, 0}, {c + 1.27f, 3.3f, .5f}, 16);
              q.st = S(0x161c20, M_CARPAINT, .1f);
              q.bbox({c - 1.15f, 1.3f, .5f}, {c + 1.15f, 2.72f, .53f}, 16);
              q.st = S(i & 1 ? 0x1f4fae : 0xb0301c, M_CARPAINT, .4f);
              q.bbox({c - 1.27f, .9f, .5f}, {c + 1.27f, 1.18f, .52f}, 16);
              decal(q, {c - .9f, 2.84f, .52f}, {1.8f, 0, 0}, {0, .36f, 0},
                    {twBus[2].x, lerp(twBus[2].y, twBus[2].w, .08f + (i % 5) * .175f), twBus[2].z, lerp(twBus[2].y, twBus[2].w, .24f + (i % 5) * .175f)}, .2f);
              q.st = S(0xfff0d0, M_GLOW, .4f, .3f);
              for (float e : {-.9f, .9f}) q.bbox({c + e - .17f, .62f, .5f}, {c + e + .17f, .82f, .53f}, 16);
            }
            decal(q, {a + 8.2f, 2.4f, .06f}, {2.4f, 0, 0}, {0, 1.17f, 0}, twBus[i % 3], .07f);
          }
        }
      }
      for (auto &w : wWalls(up)) {
        if (w.n.z > .5f)
          wTruss(w, .5f, w.w - .5f, L2 + .2f, RN + .2f, 9.6f, nr, .35f);
        else {
          wTruss(w, .5f, w.w - .5f, L2 + .2f, RN + 6.8f, 9.6f, nr);
        }
      }
      WWall n = wFace(up, {0, -1}), e = wFace(up, {1, 0});
      wBoard(e, e.w * .5f - 15, L2 - 1.6f, 30, 3.8f, twName[2], .16f, nr, 1.7f);
      wBoard(n, n.w - 46, L2 - 1.6f, 30, 3.8f, twName[2], .16f, nr, 1.7f);
      wBoard(n, 18, 8.4f, 18, 9, twWide[1], .08f, nr, 1.8f);
      wBoard(n, 60, 8.4f, 18, 9, twWide[0], .08f, nr, 1.8f, 10);
      wBoard(e, 4, 8.4f, 15, 7.5f, twWide[7], .08f, nr, 1.8f);
      Poly pent = wRect(108, 150, zN0 + 3, zN0 + 17);
      wMass(pent, RN, RN + 7, S(0x7a6a58, M_BRICK, .9f, 0, .5f), 61, nr);
      wName(wFace(pent, {0, 1}), 21, RN + 4.4f, 2, twName[2], .1f);
      parapet({x0, CURB + RN, zN1}, {172, CURB + RN, zN1});
      parapet({196, CURB + RN, zN1}, {204, CURB + RN, zN1});
      parapet({218, CURB + RN, zN1}, {x1, CURB + RN, zN1});
      parapet({x0, CURB + RN, zN0}, {x0, CURB + RN, zN1});
      parapet({x1, CURB + RN, zN0}, {x1, CURB + RN, zN1});
      parapet({x0, CURB + RN, zN0}, {x1, CURB + RN, zN0});
      stalls(156, 200, zN0 + 1.5f, 5, CURB + RN);
      stalls(216, 248, zN0 + 1.5f, 5, CURB + RN);
      stalls(110, 160, 432, 5, CURB + RN);
      post(160, 420, CURB + RN);
      post(238, 420, CURB + RN);
      post(200, 404, CURB + RN);
      post(120, 440, CURB + RN);
      wSlope({211, CURB + RN, zN1 - .1f}, {211, CURB + R1, zS0 + .1f}, 7, deck, side, SF_ASPHALT, nr, .7f);
      for (float s : {-7.f, 7.f}) parapet({211 + s, CURB + RN, zN1}, {211 + s, CURB + R1, zS0});
      m.st = S(0x6a4a34, M_METAL, .55f, 0, .15f);
      for (float s : {-7.3f, 7.3f})
        for (int i = 0; i < 2; i++) wBeam(m, {211 + s, CURB + RN - (i ? .4f : 5), zN1}, {211 + s, CURB + R1 - (i ? 5.6f : .6f), zS0}, .22f, .3f);
      if (nr) {
        for (float x : {125.f, 151.f, 176.f}) parapet({x, CURB + RN, 414}, {x, CURB + RN, 424});
        ledge({222, CURB + RN, 432}, {232, CURB + RN + .45f, 433.2f}, conc, SF_CONCRETE, "Roof Ledge", conc, false);
        wLamp({x1 + 6, 6, 420}, {1.1f, 1.2f, 1.7f}, 24);
        wLamp({210, 6, zN0 - 4}, {1.2f, 1.2f, 1.6f}, 22);
        for (float x : {120.f, 160.f, 200.f, 240.f}) wLamp({x, 5.6f, 453}, {1.1f, 1.2f, .9f}, 16);
        m.st = S(0xf4fff0, M_GLOW, .5f, .25f);
        for (float x = 106; x < 250; x += 12) m.bbox({x, CURB + L2 - .55f, 446.6f}, {x + 3, CURB + L2 - .45f, 446.9f});
        prop(PR_CONE, {184, CURB + RN, 440}, 0);
        prop(PR_SHELTER, {120, CURB, 446.6f}, PI);
        prop(PR_SHELTER, {166, CURB, 446.6f}, PI);
      }
      return;
    }
    // south wing: ramps at the west end, the hall at the east
    const float xh = 172;
    Poly lo = wRect(xh, x1, 467.5f, zS1), up = wRect(xh, x1, zS0, zS1), arm = wRect(x0, xh, zS0, 485);
    padPoly(up, CURB + R1 + .01f, deck, Finish(), 0);
    padPoly(arm, CURB + R1 + .01f, deck, Finish(), 0);
    Poly hall = wRect(197, x1, 467.5f, zS1);
    for (auto &w : wWalls(hall)) {
      MB q = wAt(w);
      q.st = side;
      q.quad({0, 0, 0}, {w.w, 0, 0}, {w.w, L2, 0}, {0, L2, 0});
      q.st = louv;
      q.quad({0, L2, 0}, {w.w, L2, 0}, {w.w, R1, 0}, {0, R1, 0});
      if (w.n.x > .5f || w.n.z > .5f) wGlass(w, 1, w.w - 1, 5, nr, 4.4f);
    }
    m.st = side;
    m.quad({x0, CURB + R1 - .9f, zS0}, {x1, CURB + R1 - .9f, zS0}, {x1, CURB + R1 - .9f, 467.5f}, {x0, CURB + R1 - .9f, 467.5f});
    m.quad({x0, CURB + R1 - .9f, 467.5f}, {197, CURB + R1 - .9f, 467.5f}, {197, CURB + R1 - .9f, 485}, {x0, CURB + R1 - .9f, 485});
    m.quad({xh, CURB + R1 - .9f, 485}, {197, CURB + R1 - .9f, 485}, {197, CURB + R1 - .9f, zS1}, {xh, CURB + R1 - .9f, zS1});
    if (nr) {
      solidPoly(hall, 0, CURB + R1, SF_ASPHALT);
      solidBox({x0, CURB + R1 - .9f, zS0}, {x1, CURB + R1, 485}, SF_ASPHALT);
      solidBox({xh, CURB + R1 - .9f, 485}, {x1, CURB + R1, zS1}, SF_ASPHALT);
    }
    for (auto &w : wWalls(wRect(x0, x1, zS0, zS1))) {
      bool west = w.n.x < -.5f, south = w.n.z > .5f;
      if (west)
        wTruss(w, .5f, w.w - 36, L2 + .2f, R1 + .2f, 9.6f, nr, .5f);
      else if (south) {
        wTruss(w, .5f, 71, 7.4f, R1 + .2f, 9.6f, nr, .5f);
        wTruss(w, 71, w.w - .5f, L2 + .2f, R1 + 6.8f, 9.6f, nr);
      } else if (w.n.x > .5f)
        wTruss(w, .5f, w.w - .5f, L2 + .2f, R1 + 6.8f, 9.6f, nr);
      else
        wTruss(w, .5f, w.w - .5f, L2 + .8f, R1 + .2f, 9.6f, nr, .35f);
      if (w.n.x > .5f) {
        wBoard(w, w.w * .5f - 15, L2 - 1.6f, 30, 3.8f, twName[2], .16f, nr, 1.7f);
        wBoard(w, w.w * .5f - 12, 10.5f, 24, 9.5f, twWide[0], .1f, nr, 1.8f, 13);
      }
    }
    // way up: east along the south side, round on the middle level, back west, round again and onto the roof
    const float za = 511.7f, zb = 495.4f, hw = 7.6f;
    Finish rd = S(0x74726e, M_ASPHALT, .9f);
    wSlope({x0 + .3f, CURB, za}, {x0 + 67, CURB + L2, za}, hw, rd, side, SF_ASPHALT, nr);
    m.st = side;
    m.bbox({x0 + 67, 0, 485}, {197, CURB + L2, zS1}, 6);
    padPoly(wRect(x0 + 67, 197, 485, zS1), CURB + L2 + .01f, rd, Finish(), 0);
    if (nr) solidBox({x0 + 67, 0, 485}, {197, CURB + L2, zS1}, SF_ASPHALT);
    wSlope({xh, CURB + L2, zb}, {119, CURB + R1, zb}, hw, rd, side, SF_ASPHALT, nr);
    padPoly(wRect(x0, 119, 484.9f, 503.4f), CURB + R1 + .01f, deck, Finish(), 0);
    m.st = side;
    m.quad({119, 0, 503.4f}, {x0, 0, 503.4f}, {x0, CURB + R1, 503.4f}, {119, CURB + R1, 503.4f});
    m.quad({x0, 0, 485}, {x0, 0, 503.4f}, {x0, CURB + R1, 503.4f}, {x0, CURB + R1, 485});
    m.quad({x0, 0, 467.5f}, {x0, 0, 485}, {x0, CURB + R1, 485}, {x0, CURB + R1, 467.5f});
    m.quad({197, 0, 467.5f}, {x0, 0, 467.5f}, {x0, CURB + R1, 467.5f}, {197, CURB + R1, 467.5f});
    m.quad({x0, 0, 485}, {xh, 0, 485}, {xh, CURB + R1, 485}, {x0, CURB + R1, 485});
    if (nr) {
      solidBox({x0, 0, 484.9f}, {119, CURB + R1, 503.6f}, SF_ASPHALT);
      solidBox({x0, 0, 467.5f}, {197, CURB + R1, 485}, SF_ASPHALT);
    }
    parapet({x0 + 1, CURB + .1f, zS1 - .4f}, {x0 + 67, CURB + L2, zS1 - .4f});
    parapet({x0 + 67, CURB + L2, zS1 - .4f}, {197, CURB + L2, zS1 - .4f});
    parapet({x0, CURB + R1, 503.4f}, {119, CURB + R1, 503.4f});
    parapet({x0, CURB + R1, zS0}, {x0, CURB + R1, 503.4f});
    parapet({119, CURB + R1, 503.4f}, {166, CURB + L2 + .8f, 503.4f});
    parapet({xh, CURB + R1, 485.2f}, {121, CURB + R1, 485.2f});
    parapet({xh, CURB + R1, 485.2f}, {xh, CURB + R1, zS1});
    parapet({xh, CURB + R1, zS1 - .4f}, {x1, CURB + R1, zS1 - .4f});
    parapet({x1, CURB + R1, zS0}, {x1, CURB + R1, zS1});
    parapet({x0, CURB + R1, zS0}, {178, CURB + R1, zS0});
    parapet({190, CURB + R1, zS0}, {204, CURB + R1, zS0});
    parapet({218, CURB + R1, zS0}, {x1, CURB + R1, zS0});
    Poly pent = wRect(222, 246, 496, 512);
    wMass(pent, R1, R1 + 6, S(0x7a6a58, M_BRICK, .9f, 0, .5f), 62, nr);
    wBoard(wFace(pent, {0, -1}), 1, R1 + .8f, 12, 5, twWide[4], .08f, nr, .3f);
    stalls(196, 220, 514.8f, 5, CURB + R1);
    stalls(222, 248, 470, 5, CURB + R1);
    stalls(104, 166, 464.5f, 5, CURB + R1);
    // the gap: a plywood and scaffold kicker on the edge of the roof, pointing across 41st Street at the other wing
    Finish ply = S(0xb8905c, M_PLY, .55f), wd = S(0x7c5c38, M_WOOD, .8f);
    wSlope({184, CURB + R1, 471.6f}, {184, CURB + R1 + 1.15f, zS0 - .4f}, 3.2f, ply, wd, SF_WOOD, nr, 0);
    if (!nr) return;
    m.st = S(0xf0641a, M_METAL, .5f);
    for (float s : {-1.f, 1.f}) {
      for (float z : {463.f, 467.f}) m.cyl({184 + s * 3.4f, CURB + R1, z}, {184 + s * 3.4f, CURB + R1 + 2.4f, z}, .04f, .04f, 6);
      m.cyl({184 + s * 3.4f, CURB + R1 + 2.3f, 463}, {184 + s * 3.4f, CURB + R1 + 2.3f, 467}, .04f, .04f, 6);
    }
    for (float s : {-1.f, 1.f}) sign({184 + s * 5.4f - 1, CURB + R1 + 1.1f, 463.4f}, {2, 0, 0}, {0, .97f, 0}, twWork[s > 0 ? 0 : 1], .03f, {1, 1, 1}, true);
    for (int i = 0; i < 5; i++)
      for (float s : {-1.f, 1.f}) prop(PR_CONE, {184 + s * (4.2f - i * .1f), CURB + R1, 474 + i * 3.f}, 0);
    m.st = S(0x5a5e60, M_METAL, .5f, 0, .4f);
    for (float z : {484.f, zb + 7.9f, zS1 - 1.2f})
      for (float x = 124; x < xh; x += 12) {
        if (z > 484.5f && z < 504) continue;
        m.bbox({x - .25f, CURB + L2, z - .25f}, {x + .25f, CURB + R1 - .9f, z + .25f});
      }
    sign({x0 - .1f, CURB + 4.6f, za - 4}, {0, 0, 8}, {0, 1.6f, 0}, twWork[3], .1f, {1, 1, 1}, true);
    sign({x0 - .1f, CURB + 6.4f, za - 2}, {0, 0, 4}, {0, 1.5f, 0}, twWork[2], .05f, {1, 1, 1}, true);
    m.st = S(0x6a4a34, M_METAL, .55f, 0, .15f);
    m.bbox({x0 - .06f, CURB + 4.3f, za - hw - .3f}, {x0 + .3f, CURB + 8.2f, za + hw + .3f});
    for (float s : {-1.f, 1.f}) {
      m.bbox({x0 - .2f, CURB, za + s * (hw + .1f) - .25f}, {x0 + .3f, CURB + 8, za + s * (hw + .1f) + .25f});
      solidBox({x0 - .2f, 0, za + s * (hw + .25f) - .25f}, {x0 + .3f, CURB + 8, za + s * (hw + .25f) + .25f}, SF_METAL);
    }
    solidBox({x0 - .1f, CURB + 4.3f, za - hw}, {x0 + .3f, CURB + 8.2f, za + hw}, SF_METAL);
    post(210, 480, CURB + R1);
    post(180, 508, CURB + R1);
    post(140, 473, CURB + R1);
    post(110, 494, CURB + R1);
    for (vec3 q : {vec3{186, L2 + 5, 500}, vec3{130, 6, 512}, vec3{x1 + 6, 6, 492}, vec3{84, 6.5f, 507}, vec3{100, 6, 511.7f}})
      wLamp(q, {1.8f, 1.7f, 1.4f}, 22);
    m.st = S(0xf4fff0, M_GLOW, .5f, .25f);
    for (float z = 488; z < 518; z += 6) m.bbox({180, CURB + R1 - 1.02f, z}, {190, CURB + R1 - .92f, z + .3f});
    ledge({226, CURB + R1, 488}, {238, CURB + R1 + .45f, 489.2f}, conc, SF_CONCRETE, "Roof Ledge", conc, false);
    pipeRail({200, CURB + R1 + .42f, 488}, {212, CURB + R1 + .42f, 488}, .036f, S(0xf2c21a, M_METAL, .35f), "Roof Bar", 3, true);
    for (int i = 0; i < 4; i++)
      if (i != 2) wCoach({205.f + i * 4.4f, CURB + R1, 510.6f}, i == 3 ? PI / 2 : -PI / 2, i & 1 ? 0x1f4fae : 0xb0301c);
    prop(PR_GARBAGE, {x1 - 2, CURB + R1, 466}, 1);
  }
  // ---- the park behind the library: one double block from 42nd to 40th. Tile 41 owns the library and the north half of the park, tile 40 the south half ----
  void wLion(vec3 p, float yaw, Finish f) {  // couchant, head up, paws out in front
    MB m = mb();
    m.X = mAt(p, yaw);
    m.st = f;
    auto rg = [&](float x, float y, float h, float w) { return Ring{{x, y, 0}, {0, h, 0}, {0, 0, w}, f.col, f.mat, f.rough}; };
    Ring body[] = {rg(-1.72f, .50f, .22f, .26f), rg(-1.5f, .56f, .50f, .56f), rg(-1.05f, .60f, .58f, .64f), rg(-.5f, .58f, .50f, .52f),
                   rg(0, .62f, .52f, .50f),      rg(.5f, .74f, .66f, .54f),   rg(.95f, .86f, .78f, .52f),   rg(1.25f, .86f, .62f, .40f)};
    m.loft(body, 8, 14);
    m.ball({.94f, 1.52f, 0}, {.46f, .56f, .50f}, 14, 9);
    m.ball({1.0f, 1.08f, 0}, {.42f, .60f, .42f}, 12, 9);
    m.ball({1.34f, 1.72f, 0}, {.38f, .36f, .33f}, 14, 9);
    m.roundBox({1.66f, 1.61f, 0}, {.21f, .13f, .17f}, .09f);
    m.ball({1.58f, 1.44f, 0}, {.22f, .10f, .15f}, 10, 6);
    m.ball({1.46f, 1.92f, 0}, {.20f, .10f, .24f}, 10, 6);
    m.st = S(f.col * .62f, f.mat, .8f);
    m.ball({1.86f, 1.68f, 0}, {.05f, .05f, .08f}, 7, 5);
    for (float s : {-1.f, 1.f}) m.ball({1.62f, 1.80f, s * .15f}, {.05f, .035f, .05f}, 6, 4);
    m.box({1.72f, 1.49f, 0}, {.10f, .010f, .14f});
    m.st = f;
    for (int k = 0; k < 3; k++)
      for (int i = 0; i < 16; i++) {
        float a = TAU * (i + k * .5f) / 16;
        vec3 n{0, sinf(a), cosf(a)}, c{1.24f - k * .22f, 1.62f - k * .05f, 0};
        float r = .52f + k * .10f + (n.y < -.3f ? .16f : 0);
        m.cyl(c + n * .24f, c + n * r + vec3{-.12f, -.10f * (1 + fabsf(n.z)), 0}, .15f, .06f, 6);
      }
    for (int i = 0; i < 9; i++) {
      float z = (i % 3 - 1) * .2f, y = 1.12f - (i / 3) * .2f;
      m.cyl({1.24f, y + .1f, z}, {1.36f, y - .22f, z * 1.1f}, .15f, .05f, 6);
    }
    for (float s : {-1.f, 1.f}) {
      m.ball({1.24f, 2.03f, s * .28f}, {.06f, .10f, .10f}, 8, 6);
      m.cyl({.75f, .34f, s * .37f}, {2.0f, .17f, s * .40f}, .23f, .15f, 10);
      m.ball({2.1f, .15f, s * .40f}, {.26f, .15f, .19f}, 10, 6);
      for (float q : {-.09f, 0.f, .09f}) m.cyl({2.2f, .12f, s * .40f + q}, {2.38f, .07f, s * .40f + q}, .055f, .04f, 6);
      m.ball({-1.05f, .44f, s * .56f}, {.56f, .42f, .22f}, 12, 8);
      m.cyl({-1.0f, .16f, s * .74f}, {-.25f, .13f, s * .78f}, .15f, .12f, 8);
      m.ball({-.16f, .12f, s * .78f}, {.20f, .12f, .15f}, 8, 5);
    }
    vec3 t[] = {{-1.68f, .45f, .1f}, {-1.95f, .2f, .5f}, {-1.5f, .11f, .98f}, {-.75f, .11f, 1.06f}};
    for (int i = 0; i < 3; i++) m.cyl(t[i], t[i + 1], .08f, .07f, 7, false);
    m.ball(t[3], {.2f, .10f, .11f}, 8, 5);
  }
  static void wChair(MB &m, vec3 p, float yaw) {  // folding green bistro chair
    mat4 X = m.X;
    m.X = X * mAt(p, yaw);
    m.st = S(0x1f4a34, M_METAL, .5f, 0, .2f);
    for (int i = 0; i < 4; i++) m.box({-.17f + i * .11f, .45f, 0}, {.04f, .012f, .2f});
    for (float y : {.66f, .80f}) m.box({-.24f, y, 0}, {.012f, .045f, .2f});
    for (float s : {-.2f, .2f}) {
      m.quad({-.26f, .88f, s - .013f}, {-.26f, .88f, s + .013f}, {.2f, 0, s + .013f}, {.2f, 0, s - .013f});
      m.quad({.2f, 0, s - .013f}, {.2f, 0, s + .013f}, {-.26f, .88f, s + .013f}, {-.26f, .88f, s - .013f});
      m.quad({.18f, .46f, s - .013f}, {.18f, .46f, s + .013f}, {-.22f, 0, s + .013f}, {-.22f, 0, s - .013f});
      m.quad({-.22f, 0, s - .013f}, {-.22f, 0, s + .013f}, {.18f, .46f, s + .013f}, {.18f, .46f, s - .013f});
    }
    m.X = X;
  }
  void wTable(float x, float z, float y, int seed, bool open) {  // round table, three or four chairs, sometimes an umbrella
    MB m = mb();
    Rng r(seed);
    m.st = S(0x1f4a34, M_METAL, .5f, 0, .2f);
    m.cyl({x, y + .70f, z}, {x, y + .73f, z}, .42f, .42f, 14);
    m.cyl({x, y, z}, {x, y + .7f, z}, .03f, .03f, 6, false);
    m.cyl({x, y, z}, {x, y + .03f, z}, .24f, .24f, 10);
    solid(SOL_CYL, {x, 0, z}, {.42f, 0, .42f}, 0, y, y + .73f, y + .73f, SF_METAL, true);
    int n = 3 + r.i(2);
    float a0 = r.r(0, 6);
    for (int i = 0; i < n; i++) {
      float a = a0 + TAU * i / n;
      wChair(m, {x + cosf(a) * .82f, y, z + sinf(a) * .82f}, a + PI + r.r(-.4f, .4f));
    }
    if (!open) return;
    static const unsigned c[] = {0x1f6a3a, 0xd8d0b8, 0xb8302a};
    m.st = S(0xc8b894, M_WOOD, .6f);
    m.cyl({x, y + .7f, z}, {x, y + 2.6f, z}, .025f, .025f, 6, false);
    m.st = S(c[r.i(3)], M_CLOTH, .9f);
    m.cyl({x, y + 2.15f, z}, {x, y + 2.6f, z}, 1.35f, .03f, 8, false);
    m.cyl({x, y + 2.6f, z}, {x, y + 2.14f, z}, .02f, 1.33f, 8, false);
  }
  void wKiosk(float x, float z, float y, int k) {  // little pavilion with a copper roof
    MB m = mb();
    m.X = mTrans({x, y, z});
    m.st = S(0x24503c, M_WOOD, .6f);
    m.bbox({-1.7f, 0, -1.7f}, {1.7f, 2.7f, 1.7f}, 4);
    m.st = S(0x6a9a84, M_METAL, .6f, 0, .2f);
    for (int i = 0; i < 4; i++) {
      float a = i * PI / 2;
      vec3 d{cosf(a), 0, sinf(a)}, s{-d.z, 0, d.x};
      m.quad(d * 2.15f + s * 2.15f + vec3{0, 2.6f, 0}, d * 2.15f - s * 2.15f + vec3{0, 2.6f, 0}, d * .5f - s * .5f + vec3{0, 3.7f, 0},
             d * .5f + s * .5f + vec3{0, 3.7f, 0});
      m.quad(d * 2.15f - s * 2.15f + vec3{0, 2.45f, 0}, d * 2.15f - s * 2.15f + vec3{0, 2.6f, 0}, d * 2.15f + s * 2.15f + vec3{0, 2.6f, 0},
             d * 2.15f + s * 2.15f + vec3{0, 2.45f, 0});
      m.quad(d * 2.15f + s * 2.15f + vec3{0, 2.45f, 0}, d * 2.15f + s * 2.15f + vec3{0, 2.6f, 0}, d * 2.15f - s * 2.15f + vec3{0, 2.6f, 0},
             d * 2.15f - s * 2.15f + vec3{0, 2.45f, 0});
    }
    m.ball({0, 3.85f, 0}, {.3f, .42f, .3f}, 8, 6);
    m.X = mat4();
    for (int i = 0; i < 4; i++) {
      float a = i * PI / 2;
      vec3 n{cosf(a), 0, sinf(a)}, r = cross(vec3{0, 1, 0}, n), o = vec3{x, y, z} + n * 1.72f;
      m.st = S(0xffe8b8, M_GLOW, .5f, .07f);
      m.quad(o - r * 1.3f + vec3{0, 1.05f, 0}, o + r * 1.3f + vec3{0, 1.05f, 0}, o + r * 1.3f + vec3{0, 2.05f, 0}, o - r * 1.3f + vec3{0, 2.05f, 0});
      m.st = S(0xb0a890, M_WOOD, .6f);
      m.box(o + n * .12f + vec3{0, 1.02f, 0}, {fabsf(r.x) * 1.4f + .13f, .03f, fabsf(r.z) * 1.4f + .13f});
      decal(m, o - r * 1.4f + n * .02f + vec3{0, 2.1f, 0}, r * 2.8f, {0, .42f, 0}, tShop[(k * 5 + 1) % (int)tShop.size()], .06f);
    }
    solidBox({x - 1.7f, 0, z - 1.7f}, {x + 1.7f, y + 2.7f, z + 1.7f}, SF_WOOD);
    wLamp({x, y + 2.3f, z + 2.6f}, {1.2f, .95f, .6f}, 9);
  }
  void wCarousel(float x, float z, float y) {
    MB m = mb();
    m.X = mTrans({x, y, z});
    m.st = S(0x7a5030, M_WOOD, .6f);
    m.cyl({0, 0, 0}, {0, .28f, 0}, 5, 5, 28);
    m.st = S(0xe8dcc0, M_PLAIN, .5f);
    m.cyl({0, .28f, 0}, {0, 4, 0}, 1.1f, 1.1f, 12);
    m.st = S(0xd8b050, M_METAL, .3f, 0, .8f);
    m.cyl({0, 3.55f, 0}, {0, 4, 0}, 5.25f, 5.25f, 28);
    for (int i = 0; i < 14; i++) {
      float a = TAU * i / 14, b = TAU * (i + 1) / 14;
      m.st = S(i & 1 ? 0xf4ecd8 : 0xb8283a, M_CLOTH, .8f);
      m.quad({cosf(b) * 5.4f, 3.95f, sinf(b) * 5.4f}, {cosf(a) * 5.4f, 3.95f, sinf(a) * 5.4f}, {cosf(a) * .3f, 6, sinf(a) * .3f},
             {cosf(b) * .3f, 6, sinf(b) * .3f});
      m.st = S(0xffe0a0, M_GLOW, .5f, .2f);
      m.box({cosf(a) * 5.28f, 3.78f, sinf(a) * 5.28f}, {.07f, .07f, .07f});
    }
    static const unsigned hc[] = {0xf4f0e8, 0x6a4630, 0xd8c8a8, 0x3a2a22, 0xb88858};
    for (int i = 0; i < 12; i++) {
      float a = TAU * i / 12, r = i & 1 ? 2.7f : 4.1f, h = .95f + .28f * sinf(i * 2.4f);
      vec3 c{cosf(a) * r, h + .28f, sinf(a) * r};
      m.st = S(0xd8b050, M_METAL, .3f, 0, .9f);
      m.cyl({c.x, .28f, c.z}, {c.x, 3.6f, c.z}, .025f, .025f, 6, false);
      mat4 X = m.X;
      m.X = X * mAt(c, a + PI / 2);
      m.st = S(hc[i % 5], M_PLAIN, .45f);
      m.ball({0, 0, 0}, {.48f, .22f, .18f}, 10, 7);
      m.cyl({.32f, .1f, 0}, {.56f, .5f, 0}, .13f, .10f, 7);
      m.ball({.68f, .5f, 0}, {.19f, .11f, .09f}, 8, 6);
      for (float s : {-.09f, .09f}) {
        m.cyl({.32f, -.1f, s}, {.56f, -.34f, s}, .05f, .04f, 5);
        m.cyl({.56f, -.34f, s}, {.44f, -.58f, s}, .04f, .035f, 5);
        m.cyl({-.34f, -.1f, s}, {-.5f, -.36f, s}, .06f, .04f, 5);
        m.cyl({-.5f, -.36f, s}, {-.62f, -.6f, s}, .04f, .035f, 5);
      }
      m.st = S(i & 1 ? 0x2a4a9a : 0xb8283a, M_CLOTH, .7f);
      m.box({-.02f, .2f, 0}, {.19f, .05f, .16f});
      m.st = S(0x2a1c14, M_PLAIN, .8f);
      m.cyl({-.46f, .08f, 0}, {-.68f, -.26f, 0}, .05f, .02f, 5);
      m.box({.4f, .42f, 0}, {.05f, .2f, .03f});
      m.X = X;
    }
    solid(SOL_CYL, {x, 0, z}, {5, 0, 5}, 0, 0, y + .28f, y + .28f, SF_WOOD);
    solid(SOL_CYL, {x, 0, z}, {1.1f, 0, 1.1f}, 0, 0, y + 4, y + 4, SF_WOOD);
    solid(SOL_CYL, {x, 0, z}, {5.3f, 0, 5.3f}, 0, y + 3.5f, y + 5, y + 5, SF_WOOD, true);
    wLamp({x, y + 3.2f, z + 2.4f}, {1.7f, 1.2f, .7f}, 13);
  }
  void library(bool nr) {
    const float x0 = 718, x1 = 762, z0 = 398, z1 = 517, zc = 457.5f, F = 2.48f, H = 22, P = 768;
    Finish mb0 = S(0xdcd6c8, M_STONE, .7f, 0, .9f), lt = S(0xe6e0d2, M_STONE, .65f, 0, .7f), step = S(0xcac4b6, M_STONE, .75f, 0, .9f),
           glass = S(0xffffff, M_WINDOW, .1f);
    MB m = mb();
    Poly body = wRect(x0, x1, z0, z1);
    for (auto &w : wWalls(body)) {
      MB q = wAt(w);
      q.st = mb0;
      q.quad({0, 0, 0}, {w.w, 0, 0}, {w.w, H, 0}, {0, H, 0});
      wBelt(w, H - 1, 1, .95f, lt);
      wBelt(w, H - 3.4f, .4f, .35f, lt);
      wBelt(w, 5.6f, .5f, .3f, lt);
      bool east = w.n.x > .9f, west = w.n.x < -.9f;
      int n = (int)roundf(w.w / 5.4f);
      float bw = w.w / n;
      for (int i = 0; i < n; i++) {
        float a = (i + .5f) * bw;
        if (east && fabsf(a - w.w * .5f) < 17.5f) continue;
        if (nr) {
          q.st = lt;
          float x = a - bw * .5f;
          q.bbox({x - .45f, 6.1f, 0}, {x + .45f, H - 3.4f, .4f}, 16);
          if (west) {
            q.st = glass;
            q.quadUV({a - .7f, 7, .06f}, {a + .7f, 7, .06f}, {a + .7f, 17.4f, .06f}, {a - .7f, 17.4f, .06f}, {i * 9.3f, 7, i * 9.3f + 1.4f, 17.4f});
          } else {
            if (east) wColumn(q, {x, 6.1f, .75f}, .5f, H - 9.5f, lt, 10);
            wArch(q, a, 8, bw * .5f, 9.4f, glass, lt, .3f, i * 9.3f, 2);
          }
          q.st = glass;
          q.quadUV({a - bw * .2f, 1.3f, .05f}, {a + bw * .2f, 1.3f, .05f}, {a + bw * .2f, 4.6f, .05f}, {a - bw * .2f, 4.6f, .05f},
                   {i * 6.2f, 1.3f, i * 6.2f + 2, 4.6f});
        } else {
          q.st = glass;
          float k = west ? .7f : bw * .27f;
          q.quadUV({a - k, 7.5f, .05f}, {a + k, 7.5f, .05f}, {a + k, 17.4f, .05f}, {a - k, 17.4f, .05f}, {i * 9.3f, 7.5f, i * 9.3f + k * 2, 17.4f});
        }
      }
      if (nr) {
        int nd = (int)(w.w / 1.2f);
        q.st = lt;
        for (int i = 0; i <= nd; i++) {
          float a = w.w * i / nd;
          q.bbox({a - .2f, H - 1.6f, 0}, {a + .2f, H - 1, .75f}, 24);
        }
      }
    }
    padPoly(body, CURB + H, S(0x7a8a80, M_ROOF, .9f), Finish(), 0);
    wMass(wRect(x0 + 6, x1 - 6, z0 + 24, z1 - 24), H, H + 4.6f, S(0xd0cabc, M_STONE, .7f, 0, .9f), 7, nr, WM_PLAINTOP);
    {
      float a = x0 + 6, c = x1 - 6, y = CURB + H + 4.6f, xm = (a + c) * .5f;
      m.st = S(0x6f9484, M_METAL, .6f, 0, .15f);
      m.quad({a, y, z0 + 24}, {a, y, z1 - 24}, {xm, y + 5.5f, z1 - 24}, {xm, y + 5.5f, z0 + 24});
      m.quad({c, y, z1 - 24}, {c, y, z0 + 24}, {xm, y + 5.5f, z0 + 24}, {xm, y + 5.5f, z1 - 24});
      m.st = mb0;
      for (float z : {z0 + 24, z1 - 24}) {
        uint32_t v = m.vert({a, y, z}, {0, 0, z < zc ? -1.f : 1.f}, {0, 0});
        m.vert({c, y, z}, {0, 0, z < zc ? -1.f : 1.f}, {c - a, 0});
        m.vert({xm, y + 5.5f, z}, {0, 0, z < zc ? -1.f : 1.f}, {(c - a) * .5f, 5.5f});
        if (z < zc)
          m.tri(v + 1, v, v + 2);
        else
          m.tri(v, v + 1, v + 2);
      }
    }
    // three great arches between paired columns, the attic above them
    Poly port = wRect(x1, P, zc - 17.5f, zc + 17.5f);
    for (auto &w : wWalls(port)) {
      if (w.n.x < -.9f) continue;
      MB q = wAt(w);
      bool f = w.n.x > .9f;
      q.st = mb0;
      if (!f) {
        q.quad({0, 0, 0}, {w.w, 0, 0}, {w.w, H + 4, 0}, {0, H + 4, 0});
        wBelt(w, H - 1, 1, 1.1f, lt);
        continue;
      }
      float c = w.w * .5f, bay = 10.4f;
      const float A = 6.2f, top = 16.5f;
      q.quad({0, 0, 0}, {w.w, 0, 0}, {w.w, F, 0}, {0, F, 0});
      q.quad({0, top, 0}, {w.w, top, 0}, {w.w, H + 4, 0}, {0, H + 4, 0});
      for (int i = 0; i < 4; i++) {
        float a = i ? c + (i - 1.5f) * bay - .5f * (bay - A) : 0, b = i < 3 ? c + (i - 1) * bay - A * .5f : w.w;
        if (i) a = c + (i - 2) * bay + A * .5f;
        q.st = mb0;
        q.quad({a, F, 0}, {b, F, 0}, {b, top, 0}, {a, top, 0});
      }
      for (int i = 0; i < 3; i++) {
        float a = c + (i - 1) * bay, ys = top - .6f - A * .5f;
        q.st = mb0;
        const int N = 10;
        for (int k = 0; k < N; k++) {
          float t0 = PI * k / N, t1 = PI * (k + 1) / N;
          vec3 p0{a + cosf(t0) * A * .5f, ys + sinf(t0) * A * .5f, 0}, p1{a + cosf(t1) * A * .5f, ys + sinf(t1) * A * .5f, 0};
          q.quad({p1.x, top, 0}, p1, p0, {p0.x, top, 0});
          q.quad(p0, p1, p1 - vec3{0, 0, 3.2f}, p0 - vec3{0, 0, 3.2f});
        }
        for (float s : {-1.f, 1.f}) {
          float e = a + s * A * .5f;
          if (s < 0)
            q.quad({e, F, 0}, {e, F, -3.2f}, {e, ys, -3.2f}, {e, ys, 0});
          else
            q.quad({e, F, -3.2f}, {e, F, 0}, {e, ys, 0}, {e, ys, -3.2f});
        }
        q.st = S(0x4a3a28, M_WOOD, .6f);
        q.quad({a - A * .5f, F, -3.1f}, {a + A * .5f, F, -3.1f}, {a + A * .5f, top, -3.1f}, {a - A * .5f, top, -3.1f});
        q.st = S(0xffe0a8, M_GLOW, .5f, .07f);
        q.quad({a - 1.5f, F, -3.05f}, {a + 1.5f, F, -3.05f}, {a + 1.5f, F + 5, -3.05f}, {a - 1.5f, F + 5, -3.05f});
        q.quad({a - 2.4f, F + 6.2f, -3.05f}, {a + 2.4f, F + 6.2f, -3.05f}, {a + 2.4f, top - 2.6f, -3.05f}, {a - 2.4f, top - 2.6f, -3.05f});
        if (nr) {
          q.st = S(0x6a5030, M_METAL, .4f, 0, .7f);
          for (float s : {-1.5f, 0.f, 1.5f}) q.bbox({a + s - .1f, F, -3.05f}, {a + s + .1f, F + 5, -2.9f}, 16);
          for (float s : {-1.2f, 0.f, 1.2f}) q.bbox({a + s - .07f, F + 6.2f, -3.05f}, {a + s + .07f, top - 2.6f, -2.95f}, 16);
          q.st = lt;
          q.bbox({a - .5f, top - .9f, 0}, {a + .5f, top + .5f, .7f}, 16);
          wLamp(wPt(w, a, F + 5, 1.6f), {1.7f, 1.35f, .85f}, 15);
        }
      }
      for (int i = 0; i < 4; i++)
        for (float s : {-.95f, .95f}) {
          float x = c + (i - 1.5f) * bay + s;
          if (nr) {
            wColumn(q, {x, F, 1.5f}, .62f, 14.6f, lt, 14);
            solid(SOL_CYL, wPt(w, x, 0, 1.5f), {.68f, 0, .68f}, 0, 0, CURB + F + 14.6f, CURB + F + 14.6f, SF_CONCRETE);
          } else {
            q.st = lt;
            q.cyl({x, F, 1.5f}, {x, F + 14.6f, 1.5f}, .64f, .58f, 7, false);
          }
        }
      q.st = lt;
      q.bbox({-.4f, 17.1f, 0}, {w.w + .4f, 18.3f, 2.3f}, 16);
      q.bbox({-.7f, 18.3f, 0}, {w.w + .7f, 19, 2.9f}, 16);
      decal(q, {1.2f, 21.2f, .06f}, {w.w - 2.4f, 0, 0}, {0, (w.w - 2.4f) * 60 / 2040, 0}, twCarve[1]);
      wBelt(w, H + 3.4f, .8f, .7f, lt);
      if (nr)
        for (int i = 0; i < 4; i++)
          for (float s : {-.95f, .95f}) wFigure(q, {c + (i - 1.5f) * bay + s, 19, 1.5f}, -PI / 2, 3.3f, S(0xe8e2d4, M_RUBBER, .7f), i & 1);
    }
    padPoly(port, CURB + H + 4.2f, S(0xc8c2b4, M_ROOF, .9f), Finish(), 0);
    // terrace over Fifth Avenue, its balustrade, two flights of steps and the pair of lions
    const float T = CURB + F, X = 771.2f, sa = zc - 20.5f, sb = zc + 20.5f;
    m.st = step;
    m.quad({x1, T, z1}, {X, T, z1}, {X, T, z0}, {x1, T, z0});
    for (auto &w : wWalls(wRect(x1, X, z0, z1), 0)) {
      if (w.n.x < -.9f) continue;
      MB q = wAt(w);
      q.st = mb0;
      q.quad({0, 0, 0}, {w.w, 0, 0}, {w.w, T, 0}, {0, T, 0});
    }
    const int N = 8;
    const float rs = F / 16, tr = .36f, land = 2.04f, xm = X + N * tr + land, xf = xm + N * tr;
    if (!nr) {
      m.st = step;
      m.quad({xf, CURB, sb}, {xf, CURB, sa}, {xm, CURB + F * .5f, sa}, {xm, CURB + F * .5f, sb});
      m.quad({xm, CURB + F * .5f, sb}, {xm, CURB + F * .5f, sa}, {X + N * tr, CURB + F * .5f, sa}, {X + N * tr, CURB + F * .5f, sb});
      m.quad({X + N * tr, CURB + F * .5f, sb}, {X + N * tr, CURB + F * .5f, sa}, {X, T, sa}, {X, T, sb});
      m.st = mb0;
      for (float s : {-1.f, 1.f}) m.bbox({X, 0, zc + s * 22.6f - 2.1f}, {X + 5.6f, CURB + 1.9f, zc + s * 22.6f + 2.1f}, 4);
      return;
    }
    solidPoly(body, 0, CURB + H, SF_CONCRETE);
    solidPoly(wRect(x1, P - 3.2f, zc - 17.5f, zc + 17.5f), 0, CURB + H + 4, SF_CONCRETE);
    solidPoly(wRect(P - 3.2f, P, zc - 17.5f, zc - 13.5f), 0, CURB + H, SF_CONCRETE);
    solidPoly(wRect(P - 3.2f, P, zc + 13.5f, zc + 17.5f), 0, CURB + H, SF_CONCRETE);
    for (float s : {-5.2f, 5.2f}) solidBox({P - 3.2f, 0, zc + s - 2.1f}, {P, CURB + H, zc + s + 2.1f}, SF_CONCRETE);
    solidBox({x1, 0, z0}, {X, T, z1}, SF_CONCRETE);
    wBalustrade({X - .3f, T, z0}, {X - .3f, T, sa - 4.6f}, lt);
    wBalustrade({X - .3f, T, sb + 4.6f}, {X - .3f, T, z1}, lt);
    wBalustrade({X, T, z0 + .3f}, {x1, T, z0 + .3f}, lt, .95f, false);
    wBalustrade({x1, T, z1 - .3f}, {X, T, z1 - .3f}, lt, .95f, false);
    wSteps({xf, CURB, zc}, PI, N, rs, tr, 20.5f, step);
    wSteps({X + N * tr, CURB + F * .5f, zc}, PI, N, rs, tr, 20.5f, step);
    m.st = step;
    m.quad({X + N * tr, CURB + F * .5f, sb}, {xm, CURB + F * .5f, sb}, {xm, CURB + F * .5f, sa}, {X + N * tr, CURB + F * .5f, sa});
    solidBox({X + N * tr, 0, sa}, {xm, CURB + F * .5f, sb}, SF_CONCRETE);
    for (float s : {-1.f, 1.f}) {
      float z = zc + s * 22.6f;
      m.st = mb0;
      m.bbox({X, 0, z - 2.1f}, {X + 5.6f, CURB + 1.75f, z + 2.1f}, 4);
      m.st = lt;
      m.bbox({X - .02f, CURB + 1.75f, z - 2.25f}, {X + 5.75f, CURB + 1.95f, z + 2.25f});
      solidBox({X, 0, z - 2.15f}, {X + 5.7f, CURB + 1.95f, z + 2.15f}, SF_CONCRETE);
      m.bbox({X + .7f, CURB + 1.95f, z - 1.05f}, {X + 5.2f, CURB + 2.35f, z + 1.05f});
      wLion({X + 2.7f, CURB + 2.35f, z}, 0, S(0xe8d8cc, M_RUBBER, .7f));
      solidBox({X + .7f, 0, z - 1.05f}, {X + 5.2f, CURB + 3.2f, z + 1.05f}, SF_CONCRETE);
      rail({{X + 5.75f, CURB + 1.96f, z - 2.2f}, {X + 5.75f, CURB + 1.96f, z + 2.2f}}, SF_CONCRETE, "Lion Ledge");
      wHubba({xf, CURB, zc + s * 20.2f}, {xm, CURB + F * .5f, zc + s * 20.2f}, .32f, .48f, lt, "Library Hubba");
      float zr = zc + s * 9;
      for (int f = 0; f < 2; f++) {
        vec3 a = f ? vec3{X + N * tr, CURB + F * .5f + .8f, zr} : vec3{xf, CURB + .8f, zr}, d{a.x - N * tr, a.y + N * rs, zr}, e{d.x - .4f, d.y, zr},
             o{0, .035f, 0};
        m.st = S(0x8a6a34, M_METAL, .35f, 0, .8f);
        m.cyl(a - o, d - o, .036f, .036f, 8);
        m.cyl(d - o, e - o, .036f, .036f, 8);
        for (vec3 p : {a, lerp(a, d, .5f), d}) m.cyl({p.x, p.y - .95f, p.z}, {p.x, p.y - .04f, p.z}, .028f, .028f, 6, false);
        rail({e, d, a}, SF_METAL, "Library Handrail");
      }
      wFlag({X - 1.4f, T, zc + s * 27}, 13, s > 0 ? 6 : 7);
      wLamp({X + 4, 5.5f, zc + s * 18}, {1.3f, 1.1f, .8f}, 14);
    }
    for (float z : {z0 + 12, z0 + 26, z1 - 26, z1 - 12}) {
      ledge({x1 + 2.6f, T, z - 3}, {x1 + 3.8f, T + .45f, z + 3}, lt, SF_CONCRETE, "Library Ledge", lt, false);
      wLamp({X - 2, T + 4, z}, {.9f, .75f, .5f}, 12);
    }
  }
  void bryant(const Block &b0, bool nr) {
    bool north = b0.n == 41;
    Block b = b0;
    const float zm = 456;
    b.pad = {north ? wRect(b.x0, b.x1, b.z0, zm) : wRect(b.x0, b.x1, zm, b.z1)};
    if (north)
      b.z1 = 450;
    else
      b.z0 = 462;
    wStreet(b, nr, true);
    if (north) library(nr);
    const float X0 = 631, X1 = 713, Z0 = 396, Z1 = 519, T = CURB + .32f, za = north ? Z0 : zm, zb = north ? zm : Z1, s = north ? -1.f : 1.f, zc = 457.5f;
    Finish gr = S(0x9a948a, M_STONE, .7f, 0, 1), cap = S(0xaaa49a, M_STONE, .5f, 0, 1), gravel = S(0xc8b898, M_GRIP, .95f), grass = S(0x4e7038, M_GRASS, .95f);
    MB m = mb();
    padPoly(wRect(X0, X1, za, zb), T, gravel, gr, .34f);
    if (nr) solidBox({X0, 0, za}, {X1, T, zb}, SF_CONCRETE);
    const float lx0 = 645, lx1 = 699, lz0 = 427, lz1 = 488;
    padPoly(wRect(lx0, lx1, std::max(za, lz0), std::min(zb, lz1)), T + .05f, grass, Finish(), 0);
    if (nr) solidBox({lx0, 0, std::max(za, lz0)}, {lx1, T + .05f, std::min(zb, lz1)}, SF_GRASS);
    const float ze = north ? lz0 : lz1;
    for (float x : {lx0 - .25f, lx1 + .25f}) {
      m.st = cap;
      m.bbox({x - .25f, T, std::max(za, lz0)}, {x + .25f, T + .16f, std::min(zb, lz1)});
    }
    m.bbox({lx0 - .5f, T, ze - .25f}, {lx1 + .5f, T + .16f, ze + .25f});
    auto plane = [&](float x, float z, int k) {
      static const unsigned lf[] = {0xb8962a, 0x9a8a2e, 0xc87a20, 0x7a8a30};
      if (nr) {
        tree(x, z, 10.5f + (k * 7 % 5) * .5f, lf[k & 3], k * 3 + 1, false);
        return;
      }
      m.st = S(0x7a6a54, M_PLAIN, .9f);
      m.cyl({x, T, z}, {x, 5, z}, .22f, .15f, 4, false);
      m.st = S(lf[k & 3], M_PLAIN, .95f);
      m.ball({x, 8, z}, {3.7f, 3.4f, 3.7f}, 6, 4);
    };
    int k = north ? 0 : 40;
    for (int row = 0; row < 2; row++)
      for (int i = 0; i < 8; i++) {
        float x = X0 + 6 + i * 10, z = north ? Z0 + 6 + row * 11 : Z1 - 6 - row * 11;
        if (!north && row && i > 5) continue;
        plane(x, z, k++);
      }
    if (!nr) {
      if (north) return;
      m.st = S(0xb8283a, M_CLOTH, .8f);
      m.cyl({700, T + 4, 498}, {700, T + 6, 498}, 5.4f, .2f, 10, false);
      return;
    }
    // granite edge around the park, open where people come in
    auto edge = [&](vec2 a, vec2 c) {
      ledge({std::min(a.x, c.x) - (a.x == c.x ? .3f : 0), CURB, std::min(a.y, c.y) - (a.y == c.y ? .3f : 0)},
            {std::max(a.x, c.x) + (a.x == c.x ? .3f : 0), T + .42f, std::max(a.y, c.y) + (a.y == c.y ? .3f : 0)}, gr, SF_CONCRETE, "Park Ledge", cap, false);
    };
    float zo = north ? Z0 : Z1;
    edge({X0 + 4, zo}, {664, zo});
    edge({680, zo}, {X1 - 4, zo});
    edge({X0, north ? Z0 + 4 : zm + 11}, {X0, north ? zm - 11 : Z1 - 4});
    for (float x : {664.f, 680.f}) {
      m.st = gr;
      m.bbox({x - .5f, CURB, zo - .5f}, {x + .5f, T + 1.3f, zo + .5f}, 4);
      m.st = cap;
      lathe(m, {x, T + 1.3f, zo}, {0, 1, 0}, {{.62f, 0}, {.62f, .12f}, {.2f, .2f}, {.36f, .5f}, {.44f, .72f}, {.1f, .8f}}, 12);
      solidBox({x - .5f, 0, zo - .5f}, {x + .5f, T + 1.3f, zo + .5f}, SF_CONCRETE);
    }
    wSlope({672, CURB, zo + s * 1.8f}, {672, T, zo}, 7.4f, S(0x9a948a, M_SIDEWALK, .9f), gr, SF_CONCRETE, true);
    wSlope({X0 - 1.8f, CURB, zm + s * 6}, {X0, T, zm + s * 6}, 5, S(0x9a948a, M_SIDEWALK, .9f), gr, SF_CONCRETE, true);
    for (float x : {X0 + 2, X1 - 2}) wSlope({x, CURB, zo + s * 1.8f}, {x, T, zo}, 1.9f, S(0x9a948a, M_SIDEWALK, .9f), gr, SF_CONCRETE, true);
    Rng r(north ? 4 : 9);
    for (int i = 0; i < 22; i++) {
      float x = r.r(X0 + 9, X1 - 8), z = north ? r.r(Z0 + 9, lz0 - 2.5f) : r.r(lz1 + 2.5f, Z1 - 9);
      if (!north && x > 692) continue;
      if (fabsf(x - 672) < 3.4f) continue;
      bool bad = false;
      for (int q = 0; q < 2; q++)
        for (int t = 0; t < 8; t++) bad |= len(vec2{x - (X0 + 6 + t * 10), z - (north ? Z0 + 6 + q * 11 : Z1 - 6 - q * 11)}) < 1.9f;
      if (!bad) wTable(x, z, T, i * 7 + b.n, i % 4 == 0);
    }
    for (int i = 0; i < 34; i++) wChair(m, {r.r(lx0 + 2, lx1 - 2), T + .05f, north ? r.r(lz0 + 2, zm) : r.r(zm, lz1 - 2)}, r.r(0, 6));
    for (float z = lz0 + 8; z < lz1; z += 15)
      if ((z < zm) == north)
        for (float x : {lx0 - 3, lx1 + 3}) bench(x, z, x < 670 ? -PI / 2 : PI / 2);
    ledge({lx0 - 9, T, zc + s * 14}, {lx0 - 7.8f, T + .42f, zc + s * 26}, gr, SF_CONCRETE, "Gravel Ledge", cap, false);
    wKiosk(X0 + 4.5f, zm + s * 16, T, north ? 0 : 1);
    wKiosk(X1 - 5, zm + s * (north ? 50 : 26), T, north ? 2 : 3);
    for (float x : {651.f, 693.f}) {
      m.st = S(0x24302a, M_METAL, .5f, 0, .3f);
      float z = zc + s * 34;
      m.cyl({x, T, z}, {x, T + 3.6f, z}, .08f, .05f, 8);
      m.st = S(0xffe8b8, M_GLOW, .5f, .4f);
      m.ball({x, T + 3.8f, z}, {.19f, .22f, .19f}, 10, 7);
      solid(SOL_CYL, {x, 0, z}, {.1f, 0, .1f}, 0, T, T + 3.9f, T + 3.9f, SF_METAL, true);
      wLamp({x, T + 3.4f, z + s * .6f}, {1.2f, 1, .65f}, 14);
    }
    if (!north) {
      wCarousel(700, 499, T);
      return;
    }
    // the fountain toward Sixth, and the poet looking down the lawn from the library side
    const float fx = 638.5f;
    m.st = S(0xb09a92, M_STONE, .5f, 0, 1);
    lathe(m, {fx, T, zc}, {0, 1, 0}, {{4.4f, 0}, {4.4f, .5f}, {4.4f, .5f}, {3.9f, .5f}, {3.9f, .5f}, {3.9f, .1f}}, 32);
    m.cyl({fx, T, zc}, {fx, T + 1.3f, zc}, .5f, .34f, 12, false);
    lathe(m, {fx, T + 1.3f, zc}, {0, 1, 0}, {{.34f, 0}, {1.0f, .16f}, {1.75f, .5f}, {1.85f, .58f}, {1.7f, .56f}, {.4f, .3f}}, 24);
    m.cyl({fx, T + 1.6f, zc}, {fx, T + 2.3f, zc}, .2f, .15f, 8, false);
    lathe(m, {fx, T + 2.3f, zc}, {0, 1, 0}, {{.15f, 0}, {.55f, .12f}, {.85f, .32f}, {.78f, .34f}, {.1f, .22f}}, 18);
    m.st = S(0x5a7a80, M_WATER, .05f);
    for (vec2 q : {vec2{3.9f, .36f}, vec2{1.72f, 1.8f}, vec2{.78f, 2.6f}}) {
      uint32_t v = m.vert({fx, T + q.y, zc}, {0, 1, 0}, {fx, zc});
      for (int i = 0; i <= 24; i++) {
        float a = -TAU * i / 24;
        m.vert({fx + cosf(a) * q.x, T + q.y, zc + sinf(a) * q.x}, {0, 1, 0}, {fx + cosf(a) * q.x, zc + sinf(a) * q.x});
      }
      for (int i = 0; i < 24; i++) m.tri(v, v + 1 + i, v + 2 + i);
    }
    solid(SOL_CYL, {fx, 0, zc}, {4.4f, 0, 4.4f}, 0, 0, T + .5f, T + .5f, SF_CONCRETE);
    solid(SOL_CYL, {fx, 0, zc}, {1.6f, 0, 1.6f}, 0, 0, T + 2.7f, T + 2.7f, SF_CONCRETE);
    std::vector<vec3> rr;
    for (int i = 0; i < 16; i++) {
      float a = TAU * i / 16;
      rr.push_back({fx + cosf(a) * 4.4f, T + .505f, zc + sinf(a) * 4.4f});
    }
    rail(rr, SF_CONCRETE, "Fountain Rim", true);
    wLamp({fx, T + 1.2f, zc + 2.6f}, {.7f, 1, 1.2f}, 9);
    m.st = gr;
    m.bbox({707, T, zc - 3}, {711, T + .5f, zc + 3}, 4);
    m.bbox({708, T + .5f, zc - 1.2f}, {710.4f, T + 2.4f, zc + 1.2f}, 4);
    solidBox({707, 0, zc - 3}, {711, T + .5f, zc + 3}, SF_CONCRETE);
    solidBox({708, 0, zc - 1.2f}, {710.4f, T + 2.4f, zc + 1.2f}, SF_CONCRETE);
    wFigure(m, {709.2f, T + 2.4f, zc}, PI, 2.7f, S(0x4a5a48, M_METAL, .5f, 0, .5f));
    for (float q : {-1.f, 1.f})
      for (int i = 0; i < 2; i++) wColumn(m, {711.6f, T, zc + q * (3.6f + i * 1.6f)}, .28f, 4.6f, S(0xdcd6c8, M_STONE, .7f, 0, .7f), 10);
    m.st = S(0xdcd6c8, M_STONE, .7f, 0, .7f);
    m.bbox({711, T + 4.6f, zc - 6}, {712.4f, T + 5.4f, zc + 6}, 4);
    rail({{707, T + .505f, zc - 3}, {707, T + .505f, zc + 3}}, SF_CONCRETE, "Poet's Ledge");
  }

  // ---- the glass hall along the river: one building over four blocks, with 35th, 36th and 37th Street running underneath it ----
  static constexpr float CV_X0 = -418, CV_X1 = -278, CV_Z0 = 696, CV_Z1 = 941;
  void wLattice(const WWall &w, float y0, float y1, float cell, bool nr) {  // the space frame behind the glass, drawn as light tubes on it
    MB m = wAt(w);
    Finish f = S(0xc4ccd0, M_METAL, .4f, 0, .7f);
    m.st = f;
    int n = std::max(1, (int)roundf(w.w / cell)), k = std::max(1, (int)roundf((y1 - y0) / cell));
    float bw = w.w / n, bh = (y1 - y0) / k, t = nr ? .07f : .14f;
    auto bar = [&](float xa, float ya, float xb, float yb) {
      vec3 d = norm(vec3{xb - xa, yb - ya, 0}), s{-d.y * t, d.x * t, 0};
      m.quad(vec3{xa, ya, .1f} - s, vec3{xb, yb, .1f} - s, vec3{xb, yb, .1f} + s, vec3{xa, ya, .1f} + s);
    };
    for (int j = 0; j <= k; j++) bar(0, y0 + j * bh, w.w, y0 + j * bh);
    if (nr)
      for (int i = 0; i <= n; i++) bar(i * bw, y0, i * bw, y1);
    int st = nr ? 1 : 3;
    for (int i = 0; i < n; i += st) {
      if (nr)
        for (int j = 0; j < k; j++) {
          bar(i * bw, y0 + j * bh, (i + 1) * bw, y0 + (j + 1) * bh);
          bar((i + 1) * bw, y0 + j * bh, i * bw, y0 + (j + 1) * bh);
        }
      else {
        float a = i * bw, c = std::min(w.w, (i + st) * bw);
        bar(a, y0, c, y1);
        bar(c, y0, a, y1);
      }
    }
    if (nr && w.w * (y1 - y0) < 1600) {
      m.st = S(0xe0e6e8, M_METAL, .3f, 0, .8f);
      for (int i = 0; i <= n; i++)
        for (int j = 0; j <= k; j++) m.box({i * bw, y0 + j * bh, .13f}, {.13f, .13f, .05f}, 16);
    }
  }
  void convention(const Block &b, bool nr) {
    wStreet(b, nr);
    const float z0 = b.n == 37 ? CV_Z0 : stZ(b.n + 1), z1 = b.n == 34 ? CV_Z1 : stZ(b.n), L1 = 7.4f, H1 = 19.4f, H2 = 28;
    Finish gl = S(0x3a4448, M_CURTAIN, .1f, 0, 3 / 8.f), gl2 = S(0x4a5a60, M_CURTAIN, .1f, 0, 0), conc = S(0x7a7872, M_STONE, .85f, 0, 1);
    MB m = mb();
    Poly pad = wCut(b.pad[0], CV_X0, CV_X1, std::max(b.z0 + 4, CV_Z0), std::min(b.z1 - 4, CV_Z1));
    wMass(pad, 0, L1, conc, 0, nr, WM_PLAINTOP);
    for (auto &w : wWalls(pad)) {
      bool east = w.n.x > .9f, west = w.n.x < -.9f;
      if (east) {
        MB q = wAt(w);
        q.st = S(0x2a3438, M_CURTAIN, .1f, 0, 1 / 8.f);
        q.quadUV({1, .4f, .06f}, {w.w - 1, .4f, .06f}, {w.w - 1, L1 - .4f, .06f}, {1, L1 - .4f, .06f}, {64, .4f, 64 + w.w - 2, L1 - .4f});
        q.st = S(0xffe8c8, M_GLOW, .5f, .10f);
        q.quad({w.w * .5f - 9, .1f, .1f}, {w.w * .5f + 9, .1f, .1f}, {w.w * .5f + 9, 3.2f, .1f}, {w.w * .5f - 9, 3.2f, .1f});
        decal(q, {w.w * .5f - 9, 0, .14f}, {9, 0, 0}, {0, 3.2f, 0}, twDoor[0], .06f);
        decal(q, {w.w * .5f, 0, .14f}, {9, 0, 0}, {0, 3.2f, 0}, twDoor[0], .06f);
        wBoard(w, w.w * .5f - 10, 4, 20, 2.6f, twName[4], .12f, nr, 1.4f);
        if (w.w > 50)
          for (float s : {-1.f, 1.f}) wBoard(w, w.w * .5f + s * 19 - 5, 2, 10, 5, twPort, .07f, nr, .3f);
        if (nr) wLamp(wPt(w, w.w * .5f, 4, 4), {1.2f, 1.2f, 1.3f}, 18);
      } else if (nr) {
        MB q = wAt(w);
        int n = (int)(w.w / (west ? 8 : 9));
        for (int i = 0; i < n; i++) {
          float x = (i + .5f) * w.w / n;
          if (west && i % 3 == 1) {
            decal(q, {x - 2.4f, 2.6f, .06f}, {4.8f, 0, 0}, {0, 2.4f, 0}, twPort, .04f);
            continue;
          }
          rollGate(q, x - 2.1f, 1.1f, 4.2f, 4.2f, twGate, i + b.n);
          q.st = S(0x1a1a1a, M_RUBBER, .9f);
          for (float s : {-2.3f, 2.3f}) q.bbox({x + s - .15f, .7f, 0}, {x + s + .15f, 1.5f, .3f}, 16);
          q.st = S(0xf5c518, M_METAL, .5f);
          q.bbox({x - 2.2f, .95f, 0}, {x + 2.2f, 1.1f, .2f}, 16);
        }
      }
    }
    // the main hall spans the streets
    Poly hall = wRect(CV_X0, CV_X1, z0, z1), up = wCut(wRect(CV_X0 + 12, CV_X1 - 12, CV_Z0 + 12, CV_Z1 - 12), -1e4f, 1e4f, z0, z1);
    auto shell = [&](const Poly &p, float y0, float y1, Finish f, float za, float zb) {
      for (auto &w : wWalls(p)) {
        bool ns = fabsf(w.n.z) > .9f;
        if (ns && fabsf(w.o.z - za) > .1f && fabsf(w.o.z - zb) > .1f) continue;
        MB q = wAt(w);
        q.st = f;
        float u = ns ? w.o.x * w.r.x : w.o.z * w.r.z;
        q.quadUV({0, y0, 0}, {w.w, y0, 0}, {w.w, y1, 0}, {0, y1, 0}, {u + 2048, y0, u + 2048 + w.w, y1});
        wLattice(w, y0, y1, 3, nr);
      }
      padPoly(p, CURB + y1, S(0x565c5e, M_ROOF, .8f), Finish(), 0);
      if (nr) solidPoly(p, CURB + y0, CURB + y1, SF_CONCRETE);
    };
    shell(hall, L1, H1, gl, CV_Z0, CV_Z1);
    shell(up, H1, H2, gl, CV_Z0 + 12, CV_Z1 - 12);
    m.st = S(0x6a6e70, M_PLAIN, .8f, .012f);
    m.quad({CV_X0, CURB + L1, z0}, {CV_X1, CURB + L1, z0}, {CV_X1, CURB + L1, z1}, {CV_X0, CURB + L1, z1});
    if (nr)
      for (float x = CV_X0 + 20; x < CV_X1 - 10; x += 24)
        for (int i = 0; i < 3; i++) {
          vec2 q{x + i * 7, lerp(z0 + 14, z1 - 14, (i + .5f) / 3)};
          if (!wHas(up, q) || (b.n >= 35 && b.n <= 36 && q.x > -350)) continue;
          m.st = S(0x9aa0a2, M_METAL, .5f, 0, .4f);
          m.bbox({q.x - 2, CURB + H2, q.y - 1.4f}, {q.x + 2, CURB + H2 + 1.8f, q.y + 1.4f}, 4);
        }
    for (int n = b.n; n <= b.n + 1; n++) {
      if (n < 35 || n > 37) continue;
      float z = stZ(n), s = n == b.n ? -1.f : 1.f;
      for (float x = CV_X0 + 8; x < CV_X1; x += 14) {
        m.st = S(0xf4fff4, M_GLOW, .5f, .3f);
        m.bbox({x, CURB + L1 - .16f, z + s * 2.6f - .16f}, {x + 5, CURB + L1 - .06f, z + s * 2.6f + .16f});
        if (nr && ((int)x / 14) % 2 == 0) wLamp({x + 2, L1 - 1, z + s * 3}, {1.1f, 1.2f, 1.1f}, 16);
        if (!nr) continue;
        vec3 c{x + 2, CURB, z + s * 7.6f};
        m.st = S(0x9a9a94, M_STONE, .8f, 0, 1);
        m.cyl(c, c + vec3{0, L1, 0}, .42f, .42f, 12, false);
        solid(SOL_CYL, c, {.45f, 0, .45f}, 0, 0, CURB + L1, CURB + L1, SF_CONCRETE);
      }
    }
    if (b.n == 36) {  // the crystal: a cube of glass with cut corners over the lobby
      Poly c = wRect(-347, -286, 806, 867);
      shell(c, H2, 40, gl2, 806, 867);
      if (nr) solidPoly(c, CURB + H1, CURB + 44, SF_CONCRETE);
      auto ws = wWalls(c, CURB + 40);
      auto wt = wWalls(wIn(c, 8), CURB + 48);
      for (size_t i = 0; i < 4; i++) {
        vec3 a = ws[i].o, d = a + ws[i].r * ws[i].w, e = wt[i].o, f = e + wt[i].r * wt[i].w;
        m.st = gl2;
        m.quad(a, d, f, e);
        m.st = S(0xc4ccd0, M_METAL, .4f, 0, .7f);
        vec3 n = norm(cross(d - a, e - a)) * .12f;
        int N = nr ? 20 : 7;
        auto tube = [&](vec3 p, vec3 q) {
          vec3 t = norm(q - p), s = cross(n, t) * (nr ? .6f : 1.2f);
          m.quad(p + n - s, p + n + s, q + n + s, q + n - s);
          m.quad(q + n - s, q + n + s, p + n + s, p + n - s);
        };
        for (int k = 0; k < N; k++) {
          float u = (float)k / N, v = (k + 1.f) / N;
          tube(lerp(a, d, u), lerp(e, f, v));
          tube(lerp(a, d, v), lerp(e, f, u));
        }
        tube(a, d);
        tube(e, f);
        tube(a, e);
        if (nr) tube(lerp(a, e, .5f), lerp(d, f, .5f));
      }
      padPoly(wIn(c, 8), CURB + 48, gl2, Finish(), 0);
      m.st = S(0xffe8c0, M_GLOW, .5f, .035f);
      for (auto &w : wWalls(wIn(c, .4f))) {
        MB q = wAt(w);
        q.quad({3, H2 + .2f, .52f}, {w.w - 3, H2 + .2f, .52f}, {w.w - 3, H2 + 1, .52f}, {3, H2 + 1, .52f});
      }
    }
    if (nr)
      for (float z = b.z0 + 8; z < std::min(b.z1, CV_Z1) - 6; z += 16) {
        wFlag({CV_X1 + 1, CURB, z}, 9, (int)z);
        if (z + 10 < std::min(b.z1, CV_Z1) - 5)
          ledge({CV_X1 + .3f, CURB, z + 3}, {CV_X1 + 1.2f, CURB + .45f, z + 11}, S(0x55504c, M_STONE, .5f, 0, 1), SF_CONCRETE, "Center Ledge",
                S(0x6a6560, M_STONE, .35f, 0, 1));
      }
    if (b.n != 34 || !nr) {
      if (b.n == 34) {
        wSlope({-287, CURB, 961}, {-350, CURB + 6.2f, 961}, 4.6f, S(0x7c6c5c, M_GRIP, .95f), S(0x64584c, M_GRIP, .95f), SF_DIRT, false);
        wSlope({-406, CURB, 961}, {-364.5f, CURB + 3.1f, 961}, 6, S(0x7c6c5c, M_GRIP, .95f), S(0x64584c, M_GRIP, .95f), SF_DIRT, false);
      }
      return;
    }
    // the lot on 34th Street: they are digging the annex. A truck ramp of packed dirt, a hole's worth of equipment, a second ramp down
    padPoly(wRect(-424, -276, 943, 973), CURB + .01f, S(0x86786a, M_GRIP, .95f), Finish(), 0);
    Finish dirt = S(0x7c6c5c, M_GRIP, .95f), side = S(0x665a4e, M_GRIP, .95f), ply = S(0xb8905c, M_PLY, .55f), steel = S(0x5a5e60, M_METAL, .5f, 0, .5f);
    wSlope({-287, CURB, 961}, {-344, CURB + 5.4f, 961}, 4.6f, dirt, side, SF_DIRT, true);
    wSlope({-344, CURB + 5.4f, 961}, {-350, CURB + 6.4f, 961}, 4.6f, ply, S(0x7c5c38, M_WOOD, .8f), SF_WOOD, true);
    wSlope({-406, CURB, 961}, {-364.5f, CURB + 3.1f, 961}, 6, dirt, side, SF_DIRT, true);
    m.st = steel;
    for (float s : {-1.f, 1.f})
      for (float x = -300; x > -350; x -= 7) {
        float y = CURB + 5.4f * (-287 - x) / 57;
        m.bbox({x - .08f, 0, 961 + s * 4.75f - .08f}, {x + .08f, y + .5f, 961 + s * 4.75f + .08f});
      }
    m.st = S(0x5a4c40, M_GRIP, 1);
    for (int i = 0; i < 14; i++) {
      float x0 = -424 + (i * 37) % 118, z = 946.5f + (i * 29) % 25, dz = (i * 13) % 7 - 3.f;
      if (z + dz < 945 || z + dz > 971.5f) dz = 0;
      for (float s : {-.8f, .8f})
        patch(m, 8, 1, [&](float u, float v) { return vec3{x0 + u * 30, CURB + .02f + .001f * i, z + s + smooth(0, 1, u) * dz + (.5f - v) * .34f}; });
    }
    static const unsigned cc[] = {0x8a3a24, 0x2a5a8a, 0x3a6a4a};
    for (int i = 0; i < 3; i++) {
      float z = 953.5f + i * 5;
      m.st = S(cc[i], M_CORRUGATE, .6f);
      m.bbox({-363.5f, CURB, z}, {-351.5f, CURB + 2.6f, z + 2.44f}, 4);
      solidBox({-363.5f, 0, z}, {-351.5f, CURB + 2.6f, z + 2.44f}, SF_METAL);
      m.st = S(cc[(i + 1) % 3], M_METAL, .6f);
      for (float x : {-363.5f, -351.5f}) m.bbox({x - .06f, CURB, z - .05f}, {x + .06f, CURB + 2.65f, z + 2.5f});
    }
    for (int i = 0; i < 6; i++) {
      m.st = S(0x9a9a92, M_STONE, .85f, 0, 1);
      float z = 946 + (i % 3) * 1.3f, y = CURB + .62f + (i / 3) * 1.1f;
      m.cyl({-318, y, z + (i / 3) * .65f}, {-310, y, z + (i / 3) * .65f}, .62f, .62f, 14);
    }
    solidBox({-318, 0, 945.4f}, {-310, CURB + 2.3f, 949.4f}, SF_CONCRETE, true);
    for (int i = 0; i < 4; i++) {
      m.st = S(0x7a4a30, M_METAL, .7f, 0, .3f);
      float y = CURB + .3f + (i / 2) * .42f;
      m.bbox({-338, y - .18f, 946 + (i % 2) * .7f}, {-324, y - .14f, 946.4f + (i % 2) * .7f});
      m.bbox({-338, y + .14f, 946 + (i % 2) * .7f}, {-324, y + .18f, 946.4f + (i % 2) * .7f});
      m.bbox({-338, y - .14f, 946.17f + (i % 2) * .7f}, {-324, y + .14f, 946.23f + (i % 2) * .7f});
    }
    solidBox({-338, 0, 945.9f}, {-324, CURB + .92f, 947.2f}, SF_METAL, true);
    rail({{-338, CURB + .93f, 947.2f}, {-324, CURB + .93f, 947.2f}}, SF_METAL, "Girder Stack");
    for (float x : {-420.f, -408.f, -396.f, -384.f, -372.f, -360.f, -348.f, -336.f, -324.f, -312.f, -300.f})
      jersey(x, 974.2f, 0, 5, 0xc8c2b4, ((int)x / 12) & 3);
    for (float s : {-1.f, 1.f}) {
      sign({-283.5f, CURB + 1.4f, 961 + s * 7 + 1.2f}, {0, 0, -2.4f}, {0, 1.17f, 0}, twWork[s > 0 ? 0 : 1], .03f, {1, 1, 1}, true);
      m.st = steel;
      for (float z : {-1.f, 1.f}) m.cyl({-283.4f, CURB, 961 + s * 7 + z}, {-283.4f, CURB + 2.6f, 961 + s * 7 + z}, .04f, .04f, 6);
      for (int i = 0; i < 4; i++) prop(PR_CONE, {-284.f - i * 3, CURB, 961 + s * 5.6f}, 0);
    }
    dumpster(-292, 948, 0, 0x2a5a3a, 1);
    wLamp({-306, 9, 967}, {3, 2.6f, 1.8f}, 30);
    wLamp({-366, 9.5f, 967}, {3, 2.6f, 1.8f}, 30);
    for (float x : {-306.f, -366.f}) {
      m.st = S(0xf2c21a, M_METAL, .5f);
      m.cyl({x, CURB, 971}, {x, CURB + 8, 971}, .09f, .07f, 8);
      m.st = S(0xfff4d0, M_GLOW, .5f, .5f);
      m.box({x, CURB + 8, 970.7f}, {.9f, .32f, .1f});
      solid(SOL_CYL, {x, 0, 971}, {.15f, 0, .15f}, 0, 0, 8, 8, SF_METAL, true);
    }
  }
  bool westNear(const Block &b) { return west(b, true); }
  bool westFar(const Block &b) { return west(b, false); }
  bool west(const Block &b, bool nr) {
    switch (b.special) {
      case BK_TIMES:
        timesBlock(b, nr);
        return true;
      case BK_EMPIRE:
        empire(b, nr);
        return true;
      case BK_HERALD:
        herald(b, nr);
        return true;
      case BK_GARDEN:
        arena(b, nr);
        return true;
      case BK_POST:
        postOffice(b, nr);
        return true;
      case BK_PORTAUTH:
        busTerminal(b, nr);
        return true;
      case BK_BRYANT:
        bryant(b, nr);
        return true;
      case BK_JAVITS:
        convention(b, nr);
        return true;
      default:
        return false;
    }
  }
