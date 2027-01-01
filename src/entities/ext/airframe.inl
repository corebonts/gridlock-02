// The aircraft: a high-wing trainer, a low-wing sport plane, a carrier jet and a light helicopter. Body axes: +x nose, +y up, +z right, y = 0 the ground under the wheels.
// Everything is cut from a few smooth surfaces: AirBody (a lofted hull) and AirWing (an airfoil between two edges). Paint, glass, seams and prints are
// patches of the same surface, so a canopy closes on its fuselage and a stripe follows the skin.
// Meshes used besides the body: VP_BUMP_F the spinner, VP_TRUNK the propeller's blades, VP_HOOD their blur at speed (all three around the origin, see
// Garage::draw), VP_BUMP_R the undercarriage, LT_BRAKE the glowing exhausts, LT_RED the beacon.

struct AirBody {  // hull along x. t goes round it in turns: 0 top, .25 right, .5 bottom. mid is the height of its widest line, which is also the sill of a cockpit
  Tab w, top, bot, mid, e;  // half width, heights, and how square it is: 1 an ellipse, less a box with round corners
  float z0 = 0;
  static AirBody tube(vec3 c, const Tab &r) {
    AirBody b;
    b.w = b.top = b.bot = r;
    for (auto &q : b.top) q.y = c.y + q.y;
    for (auto &q : b.bot) q.y = c.y - q.y;
    b.mid = {{0, c.y}};
    b.e = {{0, 1}};
    b.z0 = c.z;
    return b;
  }
  vec3 at(float x, float t) const {
    const float c = cosf(TAU * t), s = sinf(TAU * t), k = spl(e, x), y = spl(mid, x);
    return {x, y + (c > 0 ? spl(top, x) - y : y - spl(bot, x)) * sgn(c) * powf(fabsf(c), k), z0 + spl(w, x) * sgn(s) * powf(fabsf(s), k)};
  }
  float turnAt(float x, float y) const {  // t on the right side at this height
    const float m = spl(mid, x), h = y > m ? spl(top, x) - m : m - spl(bot, x), c = powf(sat(fabsf(y - m) / std::max(h, 1e-3f)), 1 / spl(e, x));
    return acosf(y > m ? c : -c) / TAU;
  }
};
struct AirWing {  // s: metres along S from o; c: 0 leading edge .. 1 trailing edge
  vec3 o, S, T;
  Tab le, te, thick;  // x of both edges and thickness over chord, along s
  vec3 at(float s, float c, float up) const {
    c = sat(c);
    const float a = spl(le, s), b = spl(te, s), y = 5 * (.2969f * sqrtf(c) - .126f * c - .3516f * c * c + .2843f * c * c * c - .1036f * c * c * c * c);
    return vec3{lerp(a, b, c), o.y, o.z} + S * s + T * (up * y * spl(thick, s) * (a - b));
  }
  float chordAt(float s, float x) const { return (spl(le, s) - x) / (spl(le, s) - spl(te, s)); }
};

template <class Builder>
struct Airframe {
  Builder &b;
  const VehSpec &s;
  MB m;
  const Finish glass, black = S(0x141618, M_PLAIN, .6f), steel = S(0x9aa0a4, M_METAL, .34f, 0, .85f), tyre = S(0x161719, M_RUBBER, .85f),
                      liner = S(0x3c4044, M_PLAIN, .85f), seam = S(0x3a3d40, M_PLAIN, .8f);
  Airframe(Builder &b_, const VehSpec &s_, unsigned pane) : b(b_), s(s_), m(&b_.o.body), glass(S(pane, M_PANE, .06f, 0, .06f)) {}
  int n(int a) const { return b.hi ? a : std::max(2, (a + 1) / 2); }
  int seg(int a) const { return b.hi ? a : std::max(4, a / 2); }  // round a rod

  // The part map(u, v) of a surface, lifted off by `off`; below zero it is the inside, seen from within. from: a point on the inner side of its middle.
  template <class F, class G>
  void patch(MB &d, F surf, G map, int nu, int nv, vec3 from, float off = 0, const vec4 *uv = nullptr) {
    auto normal = [&](vec2 a) {
      const float e = .003f;
      return norm(cross(surf(a.x + e, a.y) - surf(a.x - e, a.y), surf(a.x, a.y + e) - surf(a.x, a.y - e)));
    };
    const vec2 c = map(.5f, .5f);
    const float in = off < 0 ? -1.f : 1.f, side = dot(normal(c), surf(c.x, c.y) - from) < 0 ? -1.f : 1.f;
    const uint32_t v0 = (uint32_t)d.out->v.size();
    for (int j = 0; j <= nv; j++)
      for (int i = 0; i <= nu; i++) {
        const float u = (float)i / nu, v = (float)j / nv;
        const vec2 a = map(u, v);
        const vec3 q = normal(a) * side, p = surf(a.x, a.y) + q * off;
        d.vert(p, q * in, uv ? vec2{lerp(uv->x, uv->z, u), lerp(uv->y, uv->w, v)} : d.st.mat == M_CARPAINT ? vec2{0, 0} : vec2{p.x, p.y + p.z});  // car paint is shaded by place
      }
    for (int j = 0; j < nv; j++)
      for (int i = 0; i < nu; i++) {
        const uint32_t q = v0 + j * (nu + 1) + i;
        uint32_t k[4] = {q, q + 1, q + nu + 2, q + nu + 1};
        const vec3 p[4] = {d.out->v[k[0]].p, d.out->v[k[1]].p, d.out->v[k[2]].p, d.out->v[k[3]].p};
        if (dot(cross(p[2] - p[0], p[3] - p[1]), d.out->v[k[0]].n + d.out->v[k[2]].n) < 0) std::swap(k[1], k[3]);
        d.tri(k[0], k[1], k[2]);
        d.tri(k[0], k[2], k[3]);
      }
  }
  // ---- hulls ----
  template <class G>
  void region(MB &d, const AirBody &B, G map, int nu, int nv, float off = 0, const vec4 *uv = nullptr) {  // map gives x and t
    const vec2 c = map(.5f, .5f);
    patch(d, [&](float x, float t) { return B.at(x, t); }, map, nu, nv, {c.x, (spl(B.top, c.x) + spl(B.bot, c.x)) * .5f, B.z0}, off, uv);
  }
  void skin(MB &d, const AirBody &B, float x0, float x1, float t0, float t1, int nu, int nv, float off = 0) {
    region(d, B, [&](float u, float v) { return vec2{lerp(x0, x1, u), lerp(t0, t1, v)}; }, nu, nv, off);
  }
  // A band along both flanks between two heights that may change along x; k 0 both sides, else one.
  void band(MB &d, const AirBody &B, const Tab &y0, const Tab &y1, float x0, float x1, int nu, float off = .005f) {
    for (float k : {-1.f, 1.f})
      region(d, B,
             [&](float u, float v) {
               const float x = lerp(x0, x1, u);
               return vec2{x, k * B.turnAt(x, lerp(spl(y0, x), spl(y1, x), v))};
             },
             nu, 2, off);
  }
  void ring(MB &d, const AirBody &B, float x, float t0, float t1, float w, int nv, float off = .004f) { skin(d, B, x - w * .5f, x + w * .5f, t0, t1, 1, nv, off); }
  void print(const AirBody &B, float x0, float x1, float y, float h, vec4 uv, float off = .008f, vec3 tint = {1, 1, 1}) {  // on both flanks, readable on each
    m.st = S(tint, M_SIGN, .5f);
    for (float k : {-1.f, 1.f})
      region(m, B,
             [&](float u, float v) {
               const float x = k > 0 ? lerp(x0, x1, u) : lerp(x1, x0, u);
               return vec2{x, k * B.turnAt(x, y + (v - .5f) * h)};
             },
             n(10), 2, off, &uv);
  }
  void cap(MB &d, const AirBody &B, float x, float dir, int seg, float in = 0) {  // closes the hull at x
    const vec3 c{x, (spl(B.top, x) + spl(B.bot, x)) * .5f, B.z0}, q{dir, 0, 0};
    const uint32_t v0 = d.vert(c, q, {c.y, c.z});
    for (int i = 0; i <= seg; i++) {
      const vec3 p = lerp(B.at(x, (float)i / seg), c, in);
      d.vert(p, q, {p.y, p.z});
    }
    for (int i = 1; i <= seg; i++) d.tri(v0, v0 + i + (dir > 0), v0 + i + (dir < 0));
  }
  // Level floor at the sill, from wall to wall.
  void deck(const AirBody &B, float x0, float x1, int nu, float down = .012f) {
    patch(m, [&](float x, float z) { return vec3{x, spl(B.mid, x) - down, B.z0 + z * (spl(B.w, x) - .004f)}; },
          [&](float u, float v) { return vec2{lerp(x0, x1, u), lerp(-1.f, 1.f, v)}; }, nu, 2, {(x0 + x1) * .5f, 0, B.z0});
  }
  // ---- wings ----
  template <class G>
  void foil(MB &d, const AirWing &W, float up, G map, int nu, int nv, float off = 0, const vec4 *uv = nullptr) {  // map gives s and c
    const vec2 c = map(.5f, .5f);
    patch(d, [&](float s_, float c_) { return W.at(s_, c_, up); }, map, nu, nv, W.at(c.x, c.y, up) - W.T * up, off, uv);
  }
  void wing(const AirWing &W, float s0, float s1, int ns, Finish top, Finish under, float tip = 0) {  // tip: how much of the end is drawn finer, for round ones
    auto map = [&](float u, float v) {
      const float k = tip > 0 ? 1 - tip / (s1 - s0) : 1;
      return vec2{tip > 0 ? (u < .5f ? lerp(s0, lerp(s0, s1, k), u * 2) : lerp(lerp(s0, s1, k), s1, sinf((u - .5f) * PI))) : lerp(s0, s1, u), .5f - .5f * cosf(PI * v)};
    };
    for (float up : {1.f, -1.f}) {
      m.st = up > 0 ? top : under;
      foil(m, W, up, map, n(ns), n(14));
    }
    m.st = top;
    patch(m, [&](float c, float k) { return lerp(W.at(s1, c, -1), W.at(s1, c, 1), sat(k)); }, [](float u, float v) { return vec2{.5f - .5f * cosf(PI * u), v}; }, n(12), 1,
          W.at(s1, .5f, 0) - W.S);
  }
  void along(const AirWing &W, float up, float c0, float c1, float s0, float s1, int nu = 8, float off = .004f) {
    const bool whole = c1 - c0 > .9f;  // from edge to edge: bent at the same places as the wing under it
    foil(m, W, up, [&](float u, float v) { return vec2{lerp(s0, s1, u), whole ? clampf(.5f - .5f * cosf(PI * v), c0, c1) : lerp(c0, c1, v)}; }, n(nu),
         whole ? n(14) : std::max(1, n((int)(fabsf(c1 - c0) * 14))), off);
  }
  // The gaps round an aileron, flap or rudder, on both faces.
  void flap(const AirWing &W, float s0, float s1, float c) {
    if (!b.hi) return;
    m.st = seam;
    const float g = .010f, q = g * 1.6f / std::max(.3f, spl(W.le, s0) - spl(W.te, s0));
    for (float up : {1.f, -1.f}) {
      along(W, up, c, c + q, s0, s1, 8);
      along(W, up, c, .99f, s0, s0 + g, 1, .0045f);
      along(W, up, c, .99f, s1 - g, s1, 1, .0045f);
    }
  }
  void navLight(vec3 p, float k) {
    m.st = S(k > 0 ? 0x26df61 : 0xff3120, M_GLOW, .5f, .9f);
    m.ball(p, {.075f, .032f, .032f}, seg(8), seg(6));
  }
  // ---- fittings ----
  void wheel(MB &d, vec3 c, float r, float w, Finish hub) {  // axle along z
    static const vec2 P[] = {{-.5f, .62f}, {-.5f, .86f}, {-.36f, .97f}, {0, 1}, {.36f, .97f}, {.5f, .86f}, {.5f, .62f}};
    const int k = n(20);
    d.st = tyre;
    patch(d,
          [&](float a, float p) {
            const float q = clampf(p, 0, 5.999f);
            const vec2 h = P[(int)q], l = P[(int)q + 1], e{lerp(h.x, l.x, q - (int)q), lerp(h.y, l.y, q - (int)q)};
            return c + vec3{cosf(a) * e.y * r, sinf(a) * e.y * r, e.x * w};
          },
          [](float u, float v) { return vec2{u * TAU, v * 6}; }, k, b.hi ? 6 : 3, c);
    d.st = hub;
    d.cyl(c - vec3{0, 0, w * .40f}, c + vec3{0, 0, w * .40f}, r * .63f, r * .63f, k);
    d.st = steel;
    d.cyl(c - vec3{0, 0, w * .56f}, c + vec3{0, 0, w * .56f}, r * .20f, r * .17f, seg(10));
  }
  void strut(MB &d, vec3 a, vec3 e, float across, float thick) {  // streamlined rod: wide along x
    const vec3 ax = norm(e - a), f = norm(vec3{1, 0, 0} - ax * ax.x), q = cross(ax, f);
    Ring r[2];
    for (int i = 0; i < 2; i++) {
      r[i].c = i ? e : a;
      r[i].a = f * across;
      r[i].b = q * thick;
      r[i].col = d.st.col;
      r[i].mat = d.st.mat;
      r[i].rough = d.st.rough;
    }
    const size_t v0 = d.out->v.size();
    d.loft(r, 2, seg(10));
    if (d.st.mat == M_CARPAINT)
      for (size_t i = v0; i < d.out->v.size(); i++) d.out->v[i].uv = {0, 0};
  }
  // Instrument panel facing the seats, with a hood over it. c: middle of its face.
  void panel(vec3 c, float hw, float hh, int rows, int cols) {
    m.st = black;
    m.box(c + vec3{.03f, 0, 0}, {.03f, hh, hw});
    m.st = S(0x1b1d20, M_PLAIN, .9f);
    m.roundBox(c + vec3{.02f, hh + .02f, 0}, {.11f, .022f, hw + .015f}, .02f);
    if (!b.hi) return;
    for (int i = 0; i < rows; i++)
      for (int j = 0; j < cols; j++) {
        const float r = std::min(hh / rows, hw / cols) * .74f;
        const vec3 p = c + vec3{0, hh * (1 - (2 * i + 1.f) / rows), hw * ((2 * j + 1.f) / cols - 1)};
        m.st = S(0x8d9296, M_METAL, .4f, 0, .7f);
        m.cyl(p, p - vec3{.006f, 0, 0}, r, r, 12);
        m.st = S(0x0b0c0d, M_PLAIN, .3f);
        m.cyl(p - vec3{.006f, 0, 0}, p - vec3{.010f, 0, 0}, r * .84f, r * .84f, 12);
        const float a = i * 2.1f + j * 1.3f;
        m.st = S(0xe8e6da, M_GLOW, .5f, .22f);
        m.quad(p + vec3{-.0145f, -sinf(a) * .006f, cosf(a) * .006f}, p + vec3{-.0145f, sinf(a) * .006f, -cosf(a) * .006f},
               p + vec3{-.0145f, cosf(a) * r * .7f + sinf(a) * .003f, sinf(a) * r * .7f - cosf(a) * .003f},
               p + vec3{-.0145f, cosf(a) * r * .7f - sinf(a) * .003f, sinf(a) * r * .7f + cosf(a) * .003f});
      }
  }
  void stick(vec3 top, float floorY) {
    m.st = black;
    m.cyl({top.x + .05f, floorY, top.z}, top - vec3{0, .05f, 0}, .014f, .014f, 6, false);
    m.cyl(top - vec3{0, .06f, 0}, top + vec3{-.01f, .05f, 0}, .021f, .024f, seg(8));
  }
  // Where the pilot's hands and feet go and how tall he may sit; CarArt::sit() reads these.
  void seatPilot(float floorY, float roofY, vec3 grip, float r, float tilt) {
    b.o.floorY = floorY;
    b.o.roofY = roofY;
    b.o.helm = grip;
    b.o.helmR = r;
    b.o.helmTilt = tilt;
  }
  void propeller(int blades, float R_, float chord, Finish blade, Finish tip, Finish cone, float coneR, float coneL) {
    MB hub(&b.o.part[VP_BUMP_F]), d(&b.o.part[VP_TRUNK]), blur(&b.o.part[VP_HOOD]);
    hub.st = cone;
    const AirBody sp = AirBody::tube({0, 0, 0}, {{-.10f, coneR}, {coneL * .3f, coneR * .90f}, {coneL * .65f, coneR * .62f}, {coneL * .9f, coneR * .28f}, {coneL, .008f}});
    skin(hub, sp, -.10f, coneL, -.5f, .5f, n(10), n(24));
    hub.st = steel;
    cap(hub, sp, -.10f, -1, n(24));
    for (int k = 0; k < blades; k++) {
      const float a = TAU * k / blades;
      const vec3 r{0, cosf(a), sinf(a)}, t = cross(vec3{1, 0, 0}, r);
      for (float side : {1.f, -1.f})
        for (int part = 0; part < 2; part++) {
          d.st = part ? tip : blade;
          auto surf = [&](float q, float c) {
            const float beta = lerp(.85f, .28f, sqrtf(sat(q / R_))), w = chord * lerp(.62f, 1.f, smooth(.1f, .5f, q / R_)) * sqrtf(sat(1.02f - powf(q / R_, 9)));
            const vec3 ch = t * cosf(beta) + vec3{sinf(beta), 0, 0}, nn = cross(r, ch);
            return r * q + ch * (c * w) + nn * (side * (1 - 4 * c * c) * lerp(.030f, .007f, q / R_));
          };
          const vec3 from = surf(R_ * (part ? .95f : .5f), 0) - cross(r, t * cosf(.5f) + vec3{sinf(.5f), 0, 0}) * (side * .1f);
          patch(d, surf, [&](float u, float v) { return vec2{lerp(part ? R_ * .9f : .05f, part ? R_ : R_ * .9f, u), v - .5f}; }, part ? 4 : n(9), n(6), from);
        }
      // seen while it spins: a thin smear instead of the blade
      blur.st = S(0x2a2c2e, M_PANE, .5f);
      for (int i = 0; i < 6; i++) {
        const float a0 = a + (i - 3) * .13f, a1 = a0 + .13f;
        const vec3 p{0, cosf(a0), sinf(a0)}, q{0, cosf(a1), sinf(a1)};
        blur.quad(p * coneR, p * R_, q * R_, q * coneR);
      }
    }
  }

  // ---- 0. high-wing trainer: four seats, struts, fixed gear ----
  void trainer(vec4 tName, vec4 tReg) {
    const Finish white = S(0xeee9da, M_CARPAINT, .28f), blue = S(0x154572, M_CARPAINT, .28f), gold = S(0xc98a22, M_CARPAINT, .30f), beige = S(0x9a8c74, M_CLOTH, .9f);
    AirBody B;
    B.w = {{-4.1f, .03f}, {-3, .15f}, {-2, .29f}, {-1, .45f}, {-.2f, .53f}, {.6f, .56f}, {1.8f, .56f}, {2.4f, .53f}, {3.2f, .47f}, {3.7f, .41f}, {3.95f, .33f}, {4.04f, .22f}};
    B.top = {{-4.1f, 1.70f}, {-3, 1.72f}, {-2, 1.79f}, {-1.25f, 1.90f}, {-.4f, 2.10f}, {.2f, 2.15f}, {1.3f, 2.15f}, {1.62f, 2.13f}, {2.42f, 1.735f}, {3, 1.70f}, {3.7f, 1.65f}, {3.95f, 1.59f}, {4.04f, 1.53f}};
    B.bot = {{-4.1f, 1.52f}, {-3, 1.27f}, {-2, 1.02f}, {-1, .78f}, {0, .65f}, {1.5f, .62f}, {2.6f, .68f}, {3.3f, .82f}, {3.8f, 1.02f}, {4.04f, 1.22f}};
    B.mid = {{-4.1f, 1.62f}, {-3, 1.50f}, {-2, 1.44f}, {-1, 1.44f}, {2.2f, 1.44f}, {3, 1.42f}, {4.04f, 1.40f}};
    B.e = {{-4, .95f}, {-2, .80f}, {-.5f, .58f}, {1.8f, .56f}, {2.6f, .66f}, {3.6f, .74f}, {4.04f, .9f}};
    const float A = -1.12f, F = 2.36f;  // the cabin
    m.st = white;
    skin(m, B, -4.1f, A, -.5f, .5f, n(14), n(32));
    skin(m, B, F, 4.04f, -.5f, .5f, n(14), n(32));
    skin(m, B, A, F, .25f, .75f, n(18), n(16));
    cap(m, B, 4.04f, 1, n(32));
    m.st = liner;
    cap(m, B, A, 1, n(32), .05f);
    cap(m, B, F, -1, n(32), .05f);
    // roof, pillars and window frames; g: glass
    const float side = .098f, X[] = {A, -1.02f, -.52f, -.42f, .42f, .52f, 1.56f, 1.66f, F};
    auto upper = [&](float x0, float x1, float t0, float t1, bool g, int nu, int nv) {
      m.st = g ? glass : white;
      skin(m, B, x0, x1, t0, t1, nu, nv, g ? -.008f : 0);  // panes sit back in their frames, so that the two stay apart in the coarse levels too
      if (!g && b.hi) {
        m.st = beige;
        skin(m, B, x0, x1, t0, t1, nu, nv, -.02f);
      }
    };
    for (int i = 0; i < 8; i++) {
      const bool screen = i == 7, back = i == 1, win = i == 3 || i == 5;
      const int nu = std::max(1, n(i == 7 ? 8 : i & 1 ? 5 : 1));
      if (screen)
        upper(X[i], X[i + 1], -.25f, .25f, true, nu, n(18));
      else {
        upper(X[i], X[i + 1], -side, side, back, nu, n(8));
        for (float k : {-1.f, 1.f}) upper(X[i], X[i + 1], k * side, k * .25f, win, nu, n(6));
      }
    }
    m.st = white;
    ring(m, B, F, -.25f, .25f, .05f, n(18), .006f);
    band(m, B, {{0, 1.415f}}, {{0, 1.465f}}, A, F, n(12), .006f);
    // the inside
    m.st = liner;
    if (b.hi) skin(m, B, A, F, .25f, .75f, 10, 12, -.025f);
    m.bbox({-.3f, .74f, -.32f}, {F - .02f, .765f, .32f});
    const vec3 hip = s.seat;
    for (float z : {-1.f, 1.f}) b.seat(b.o.body, {hip.x, hip.y, z * fabsf(hip.z)}, .215f, S(0x4a5a6a, M_CLOTH, .9f), .26f, .27f);
    if (b.hi) b.bench(b.o.body, {hip.x - .98f, hip.y + .02f, 0}, .44f, S(0x4a5a6a, M_CLOTH, .9f), .30f, .25f);
    const vec3 yoke{hip.x + .43f, hip.y + .29f, hip.z};
    seatPilot(.765f, 2.10f, yoke, .13f, .20f);
    panel({hip.x + .74f, 1.35f, 0}, .47f, .17f, 2, 7);
    m.st = black;
    deck(B, hip.x + .80f, F, 2, -.04f);
    for (float z : {-1.f, 1.f}) {
      const vec3 y{yoke.x, yoke.y, z * fabsf(yoke.z)};
      m.st = black;
      m.cyl(y, {hip.x + .75f, y.y + .02f, y.z}, .016f, .016f, 6, false);
      m.box(y, {.016f, .018f, .10f});
      for (float q : {-1.f, 1.f}) m.cyl(y + vec3{0, -.03f, q * .115f}, y + vec3{-.012f, .085f, q * .125f}, .016f, .015f, 6);
    }
    // paint: a broad cheatline that sweeps up the fin, with a thin gold one under it
    m.st = blue;
    band(m, B, {{-4, 1.52f}, {-2.5f, 1.36f}, {0, 1.13f}, {2.4f, 1.10f}, {3.9f, 1.28f}}, {{-4, 1.62f}, {-2.5f, 1.54f}, {0, 1.33f}, {2.4f, 1.30f}, {3.9f, 1.42f}}, -4, 3.98f, n(30));
    m.st = gold;
    band(m, B, {{-4, 1.49f}, {-2.5f, 1.30f}, {0, 1.065f}, {2.4f, 1.04f}, {3.9f, 1.23f}}, {{-4, 1.505f}, {-2.5f, 1.335f}, {0, 1.10f}, {2.4f, 1.072f}, {3.9f, 1.255f}}, -4, 3.96f, n(30));
    print(B, -2.35f, -1.38f, 1.655f, .175f, tReg);
    print(B, 2.62f, 3.42f, 1.50f, .15f, tName);
    // doors, cowling joints, inlets, exhaust, lamp
    if (b.hi) {
      m.st = seam;
      for (float k : {-1.f, 1.f}) {
        for (float x : {.47f, 1.61f}) skin(m, B, x - .005f, x + .005f, k * .255f, k * .385f, 1, 8, .0085f);
        skin(m, B, .47f, 1.61f, k * .384f, k * .3865f, 8, 1, .0085f);
        m.st = steel;
        const vec3 h = B.at(.62f, k * .262f);
        m.box(h + vec3{0, 0, k * .018f}, {.07f, .013f, .010f});
        m.st = seam;
      }
      for (float x : {2.5f, 3.62f}) ring(m, B, x, -.5f, .5f, .010f, 40, .009f);
    }
    m.st = black;
    for (float z : {-.17f, .17f}) {
      m.cyl({4.02f, 1.44f, z}, {4.046f, 1.44f, z}, .062f, .062f, seg(14));
      m.cyl({4.02f, 1.44f, z * .72f}, {4.049f, 1.44f, z * .72f}, .050f, .050f, seg(14));
    }
    m.st = steel;
    m.cyl({3.2f, .84f, .20f}, {3.02f, .60f, .22f}, .035f, .035f, seg(10), false);
    m.st = S(0xf4f0dc, M_GLOW, .2f, .35f);
    m.cyl({3.90f, 1.20f, 0}, {4.02f, 1.20f, 0}, .06f, .06f, seg(12));
    // wings
    for (float k : {-1.f, 1.f}) {
      const AirWing W{{0, 2.17f, 0}, norm(vec3{0, .03f, k}), {0, 1, 0}, {{0, 1.72f}, {2.7f, 1.72f}, {5.2f, 1.50f}, {5.45f, 1.38f}, {5.6f, .95f}}, {{0, .09f}, {2.7f, .09f}, {5.2f, .33f}, {5.45f, .40f}, {5.6f, .62f}}, {{0, .125f}, {5, .12f}, {5.6f, .06f}}};
      wing(W, 0, 5.6f, 14, white, white, .45f);
      m.st = blue;
      for (float up : {1.f, -1.f}) along(W, up, .012f, .985f, 4.62f, 4.95f, 2, .005f);
      m.st = gold;
      for (float up : {1.f, -1.f}) along(W, up, .012f, .985f, 4.50f, 4.56f, 1, .005f);
      flap(W, .75f, 2.65f, .73f);
      flap(W, 2.72f, 4.42f, .75f);
      navLight({1.20f, 2.33f, k * 5.52f}, k);
      m.st = white;
      strut(m, {.96f, .80f, k * .50f}, {1.02f, 2.17f, k * 2.55f}, .062f, .022f);
      m.st = steel;
      if (b.hi && k < 0) {  // pitot tube
        m.cyl({1.2f, 2.10f, k * 3.1f}, {1.25f, 2.00f, k * 3.1f}, .012f, .012f, 6, false);
        m.cyl({1.25f, 2.00f, k * 3.1f}, {1.62f, 2.00f, k * 3.1f}, .011f, .008f, 6);
      }
      const AirWing H{{0, 1.60f, 0}, {0, 0, k}, {0, 1, 0}, {{0, -2.98f}, {1.4f, -3.22f}, {1.62f, -3.36f}, {1.7f, -3.60f}}, {{0, -4.12f}, {1.4f, -4.06f}, {1.62f, -3.98f}, {1.7f, -3.82f}}, {{0, .09f}, {1.7f, .06f}}};
      wing(H, 0, 1.7f, 8, white, white, .3f);
      flap(H, .12f, 1.5f, .58f);
    }
    const AirWing V{{0, 1.60f, 0}, {0, 1, 0}, {0, 0, 1}, {{0, -2.35f}, {.28f, -2.95f}, {.45f, -3.12f}, {1.22f, -3.60f}, {1.33f, -3.75f}}, {{0, -4.12f}, {1.22f, -4.20f}, {1.33f, -4.17f}}, {{0, .05f}, {.4f, .09f}, {1.33f, .08f}}};
    wing(V, 0, 1.33f, 12, blue, blue, .2f);
    m.st = gold;
    for (float up : {1.f, -1.f}) along(V, up, .012f, .985f, 1.04f, 1.09f, 1, .005f);
    flap(V, .14f, 1.02f, .62f);
    beacon({-3.92f, 2.96f, 0});
    m.st = steel;
    if (b.hi)
      for (float z : {-.2f, .25f}) m.cyl({.3f + z, 2.27f, z}, {.05f + z, 2.60f, z}, .007f, .004f, 5);
    // gear
    MB g(&b.o.part[VP_BUMP_R]);
    for (float k : {-1.f, 1.f}) {
      const vec3 hub{s.axR, .30f, k * s.track};
      g.st = white;
      strut(g, {s.axR + .08f, .76f, k * .34f}, {s.axR, .33f, k * (s.track - .10f)}, .075f, .020f);
      wheel(g, hub, .30f, .17f, white);
      g.st = steel;
      g.cyl({s.axR, .31f, k * (s.track - .14f)}, hub, .03f, .03f, seg(8));
    }
    noseLeg(g, .27f, .85f, white);
    propeller(2, .97f, .165f, S(0x24272a, M_METAL, .4f, 0, .3f), S(0xe4e0d2, M_METAL, .4f, 0, .1f), S(0xe9e5d8, M_METAL, .25f, 0, .1f), .17f, .34f);
  }
  void noseLeg(MB &g, float r, float top, Finish hub) {
    g.st = steel;
    const vec3 c{s.axF, r, 0};
    g.cyl(c + vec3{-.02f, .34f, 0}, {s.axF - .06f, top, 0}, .034f, .042f, seg(10));
    for (float z : {-.10f, .10f}) g.cyl(c + vec3{0, 0, z}, c + vec3{-.02f, .36f, z * .7f}, .018f, .020f, seg(7));
    g.box(c + vec3{-.02f, .36f, 0}, {.03f, .025f, .09f});
    wheel(g, c, r, .13f, hub);
  }
  void beacon(vec3 p) {  // the lamp, and its flash
    m.st = S(0x8a1a12, M_PLAIN, .15f);
    m.ball(p, {.045f, .05f, .045f}, seg(10), seg(6));
    MB l(&b.o.lit[LT_RED]);
    l.st = S(0xff3020, M_GLOW, .3f, 1);
    l.ball(p, {.065f, .07f, .065f}, 10, 6);
  }

  // ---- 1. low-wing sport plane: bubble canopy, sunburst wings, wheel fairings ----
  void sport(vec4 tName, vec4 tReg) {
    const Finish red = S(0xb3231b, M_CARPAINT, .25f), cream = S(0xffe6af, M_CARPAINT, .28f), navy = S(0x18222e, M_CARPAINT, .28f);
    AirBody B;
    B.w = {{-3.5f, .03f}, {-3, .10f}, {-2, .23f}, {-1, .38f}, {0, .45f}, {1, .47f}, {2, .47f}, {2.8f, .44f}, {3.2f, .37f}, {3.42f, .28f}, {3.5f, .19f}};
    B.top = {{-3.5f, 1.50f}, {-3, 1.53f}, {-2.2f, 1.61f}, {-1.62f, 1.72f}, {-1.2f, 1.89f}, {-.75f, 2.07f}, {-.4f, 2.11f}, {0, 2.06f}, {.45f, 1.90f}, {.95f, 1.72f}, {1.4f, 1.685f}, {2.2f, 1.65f}, {3, 1.58f}, {3.42f, 1.50f}, {3.5f, 1.44f}};
    B.bot = {{-3.5f, 1.36f}, {-3, 1.21f}, {-2, .99f}, {-1, .80f}, {0, .72f}, {1, .71f}, {2, .77f}, {3, .97f}, {3.42f, 1.14f}, {3.5f, 1.24f}};
    B.mid = {{-3.5f, 1.43f}, {-2, 1.45f}, {-1.4f, 1.54f}, {0, 1.57f}, {.9f, 1.53f}, {2, 1.38f}, {3.5f, 1.34f}};
    B.e = {{-3.4f, 1}, {-2, .92f}, {0, .82f}, {2, .80f}, {3.5f, 1}};
    const float A = -1.62f, F = 1.05f;
    auto front = [&](float t) { return F - .28f * powf(fabsf(t) * 4, 2); };
    auto back = [&](float t) { return A + .22f * powf(fabsf(t) * 4, 2); };
    m.st = red;
    skin(m, B, -3.5f, A, -.5f, .5f, n(12), n(32));
    skin(m, B, F, 3.5f, -.5f, .5f, n(16), n(32));
    skin(m, B, A, F, .25f, .75f, n(16), n(16));
    region(m, B, [&](float u, float v) { const float t = v * .5f - .25f; return vec2{lerp(front(t), F, u), t}; }, 2, n(16));
    region(m, B, [&](float u, float v) { const float t = v * .5f - .25f; return vec2{lerp(A, back(t), u), t}; }, 2, n(16));
    cap(m, B, 3.5f, 1, n(32));
    m.st = glass;
    region(m, B, [&](float u, float v) { const float t = v * .5f - .25f; return vec2{lerp(back(t), front(t), u), t}; }, n(20), n(18));
    // canopy frame: both ends, the hoop where it slides back, and the rail
    m.st = red;
    region(m, B, [&](float u, float v) { const float t = v * .5f - .25f; return vec2{front(t) + (u - .8f) * .06f, t}; }, 1, n(18), .007f);
    region(m, B, [&](float u, float v) { const float t = v * .5f - .25f; return vec2{back(t) + (u - .2f) * .06f, t}; }, 1, n(18), .007f);
    region(m, B, [&](float u, float v) { const float t = v * .5f - .25f; return vec2{.42f + (u - .5f) * .05f - .12f * powf(fabsf(t) * 4, 2), t}; }, 1, n(18), .007f);
    m.st = navy;
    for (float k : {-1.f, 1.f}) skin(m, B, A + .2f, F - .27f, k * .240f, k * .256f, n(12), 1, .008f);
    // the inside
    const vec3 hip = s.seat;
    m.st = liner;
    if (b.hi) skin(m, B, A, F, .25f, .75f, 12, 12, -.022f);
    m.bbox({-.6f, .82f, -.20f}, {.9f, .845f, .20f});
    m.st = S(0x24272a, M_PLAIN, .9f);
    for (float k : {-1.f, 1.f}) m.bbox({-.48f, .85f, k > 0 ? .21f : -.33f}, {.9f, 1.07f, k > 0 ? .33f : -.21f});  // over the wing's roots
    cap(m, B, A, 1, n(32), .05f);
    cap(m, B, F, -1, n(32), .05f);
    deck(B, A, hip.x - .32f, 4);
    deck(B, hip.x + .74f, F, 3);
    b.seat(b.o.body, hip, .20f, S(0x2a2c30, M_CLOTH, .9f), .30f, .30f);
    seatPilot(.845f, 2.04f, {hip.x + .40f, hip.y + .16f, 0}, .045f, .1f);
    stick(b.o.helm, .845f);
    panel({hip.x + .70f, 1.47f, 0}, .31f, .15f, 2, 5);
    // paint: a cream flash along the flank with a navy edge
    m.st = navy;
    band(m, B, {{-3.4f, 1.41f}, {-1, 1.13f}, {1.6f, .98f}, {3.4f, 1.24f}}, {{-3.4f, 1.47f}, {-1, 1.37f}, {1.6f, 1.31f}, {3.4f, 1.40f}}, -3.35f, 3.4f, n(26));
    m.st = cream;
    band(m, B, {{-3.2f, 1.43f}, {-1, 1.165f}, {1.6f, 1.015f}, {3.4f, 1.27f}}, {{-3.2f, 1.45f}, {-1, 1.335f}, {1.6f, 1.275f}, {3.4f, 1.37f}}, -3.1f, 3.4f, n(26), .0095f);
    print(B, 1.55f, 2.75f, 1.145f, .20f, tName, .015f);
    print(B, -2.55f, -1.35f, 1.315f, .15f, tReg, .015f);
    if (b.hi) {
      m.st = seam;
      for (float x : {1.42f, 3.16f}) ring(m, B, x, -.5f, .5f, .009f, 40, .0135f);
    }
    m.st = black;
    for (float z : {-1.f, 1.f}) {
      m.ball({3.36f, 1.31f, z * .215f}, {.10f, .055f, .085f}, seg(14), seg(8));
      m.st = steel;
      m.cyl({2.85f, 1.00f, z * .17f}, {2.52f, .78f, z * .19f}, .032f, .032f, seg(10), false);
      m.st = black;
    }
    // wings
    for (float k : {-1.f, 1.f}) {
      const AirWing W{{0, .93f, 0}, norm(vec3{0, .055f, k}), {0, 1, 0}, {{0, 1.22f}, {.45f, 1.20f}, {3.8f, .86f}, {4.05f, .76f}, {4.2f, .40f}}, {{0, -.50f}, {.45f, -.48f}, {3.8f, -.20f}, {4.05f, -.13f}, {4.2f, .10f}}, {{0, .15f}, {3.8f, .13f}, {4.2f, .06f}}};
      wing(W, .30f, 4.2f, 14, red, red, .4f);
      // sunburst: rays from the wing root to the edge
      const float ox = -.28f, oz = .30f;
      auto inside = [&](float x, float z) { const float c = z > 4.17f ? 9 : W.chordAt(z, x); return c > .06f && c < .985f; };
      for (int i = 0; i < 6; i++) {
        const float a0 = .02f + i * .235f - .06f * (i == 0), wide = i ? .115f : .10f;
        m.st = i & 1 ? navy : cream;
        foil(m, W, 1,
             [&](float u, float v) {
               const float a = a0 + wide * v, dx = sinf(a * .92f), dz = cosf(a * .92f);
               float r = .30f;
               while (r < 5 && inside(ox + dx * (r + .02f), oz + dz * (r + .02f))) r += .02f;
               const float q = lerp(.30f, r, u), z = oz + dz * q;
               return vec2{z, W.chordAt(z, ox + dx * q)};
             },
             n(16), 3, b.hi ? .006f : .016f);
      }
      m.st = cream;
      along(W, -1, .015f, .985f, 2.35f, 2.80f, 2, .005f);
      along(W, -1, .015f, .985f, 3.15f, 3.60f, 2, .005f);
      flap(W, .55f, 1.75f, .76f);
      flap(W, 1.82f, 3.72f, .74f);
      navLight({.62f, 1.155f, k * 4.12f}, k);
      const AirWing H{{0, 1.52f, 0}, {0, 0, k}, {0, 1, 0}, {{0, -2.55f}, {1.3f, -2.82f}, {1.45f, -2.94f}, {1.52f, -3.14f}}, {{0, -3.55f}, {1.3f, -3.46f}, {1.45f, -3.40f}, {1.52f, -3.28f}}, {{0, .10f}, {1.52f, .06f}}};
      wing(H, 0, 1.52f, 8, red, red, .25f);
      m.st = cream;
      for (float up : {1.f, -1.f}) along(H, up, .015f, .985f, 1.02f, 1.22f, 1, .005f);
      flap(H, .14f, 1.36f, .55f);
    }
    const AirWing V{{0, 1.46f, 0}, {0, 1, 0}, {0, 0, 1}, {{0, -2.25f}, {.2f, -2.62f}, {1.12f, -3.12f}, {1.24f, -3.28f}}, {{0, -3.58f}, {1.12f, -3.60f}, {1.24f, -3.55f}}, {{0, .05f}, {.3f, .09f}, {1.24f, .08f}}};
    wing(V, 0, 1.24f, 12, red, red, .2f);
    m.st = navy;
    for (float up : {1.f, -1.f}) along(V, up, .015f, .985f, .50f, .90f, 2, .005f);
    m.st = cream;
    for (float up : {1.f, -1.f}) along(V, up, .018f, .982f, .56f, .84f, 2, .0095f);
    flap(V, .16f, 1.06f, .56f);
    beacon({-3.40f, 2.73f, 0});
    // gear in fairings
    MB g(&b.o.part[VP_BUMP_R]);
    for (float k : {-1.f, 0.f, 1.f}) {
      const vec3 hub{k == 0 ? s.axF : s.axR, .26f, k * s.track};
      if (k != 0) {
        g.st = red;
        strut(g, {hub.x + .02f, .90f, k * (s.track - .30f)}, {hub.x, .38f, k * s.track}, .060f, .022f);
      } else {
        g.st = steel;
        g.cyl({hub.x, .40f, 0}, {hub.x - .05f, .92f, 0}, .034f, .042f, seg(10));
      }
      AirBody f = AirBody::tube({0, .30f, hub.z}, {{hub.x - .62f, .012f}, {hub.x - .35f, .075f}, {hub.x, .125f}, {hub.x + .25f, .105f}, {hub.x + .40f, .012f}});
      f.top = {{hub.x - .62f, .31f}, {hub.x - .3f, .41f}, {hub.x + .02f, .50f}, {hub.x + .28f, .42f}, {hub.x + .40f, .31f}};
      f.bot = {{hub.x - .62f, .29f}, {hub.x - .3f, .20f}, {hub.x + .28f, .19f}, {hub.x + .40f, .29f}};
      g.st = red;
      skin(g, f, hub.x - .62f, hub.x + .40f, -.5f, .5f, n(12), n(16));
      g.st = cream;
      band(g, f, {{hub.x - .5f, .295f}, {hub.x + .3f, .275f}}, {{hub.x - .5f, .315f}, {hub.x + .3f, .345f}}, hub.x - .5f, hub.x + .34f, n(8));
      wheel(g, hub, .26f, .12f, steel);
    }
    propeller(3, .93f, .155f, S(0x1c1e20, M_METAL, .4f, 0, .2f), S(0xe8c23a, M_METAL, .4f, 0, .1f), S(0xffe6af, M_METAL, .25f, 0, .1f), .19f, .42f);
  }

  // ---- 2. carrier jet: two engines, two fins, rocket pods where AirTraffic::fire() lets go of the rockets (z = 3 and -3, y = 1.24) ----
  void fighter(vec4 tName, vec4 tNumber, vec4 tStar, vec4 tFin) {
    const Finish top = S(0x7f898f, M_PLAIN, .46f), under = S(0x9fa8ac, M_PLAIN, .48f), dark = S(0x4c555b, M_PLAIN, .5f), navy = S(0x1d2a36, M_PLAIN, .42f),
                 gold = S(0xc79a34, M_PLAIN, .45f), burnt = S(0x4d4a48, M_METAL, .42f, 0, .75f), hot = S(0x6a625c, M_METAL, .38f, 0, .85f), white = S(0xd8d8d0, M_PLAIN, .5f);
    AirBody B;
    B.w = {{-6.6f, .84f}, {-6, .92f}, {-5, .98f}, {-3, 1.0f}, {-2, .95f}, {-1, .84f}, {0, .74f}, {1, .67f}, {2, .62f}, {3, .59f}, {4, .55f}, {5, .47f}, {6, .35f}, {6.7f, .22f}, {7.2f, .09f}, {7.4f, .02f}};
    B.top = {{-6.6f, 2.12f}, {-5, 2.20f}, {-3, 2.28f}, {-1, 2.33f}, {1, 2.38f}, {2, 2.46f}, {2.7f, 2.60f}, {3.3f, 2.70f}, {3.8f, 2.68f}, {4.4f, 2.50f}, {5, 2.22f}, {5.4f, 2.09f}, {6, 1.99f}, {6.7f, 1.86f}, {7.2f, 1.73f}, {7.4f, 1.655f}};
    B.bot = {{-6.6f, 1.36f}, {-5, 1.24f}, {-3, 1.13f}, {0, 1.09f}, {2, 1.11f}, {4, 1.16f}, {5, 1.22f}, {6, 1.34f}, {6.7f, 1.46f}, {7.2f, 1.57f}, {7.4f, 1.63f}};
    B.mid = {{-6.6f, 1.75f}, {-3, 1.72f}, {0, 1.74f}, {1.5f, 1.90f}, {2.4f, 2.02f}, {4.6f, 2.02f}, {5.3f, 1.93f}, {6.2f, 1.76f}, {7.4f, 1.64f}};
    B.e = {{-6.6f, .72f}, {-3, .66f}, {0, .70f}, {2, .86f}, {5, .95f}, {7, 1}};
    const float A = 2.05f, F = 5.18f;
    auto front = [&](float t) { return F - .42f * powf(fabsf(t) * 4, 2); };
    auto back = [&](float t) { return A + .30f * powf(fabsf(t) * 4, 2); };
    auto hull = [&](float x0, float x1, int nu) {  // darker above, paler below
      m.st = top;
      skin(m, B, x0, x1, -.25f, .25f, nu, n(18));
      m.st = under;
      skin(m, B, x0, x1, .25f, .75f, nu, n(18));
    };
    hull(-6.6f, A, n(24));
    hull(F, 6.45f, n(6));
    m.st = S(0x6c757a, M_PLAIN, .5f);
    skin(m, B, 6.45f, 7.4f, -.5f, .5f, n(8), n(36));
    m.st = under;
    skin(m, B, A, F, .25f, .75f, n(14), n(18));
    m.st = top;
    region(m, B, [&](float u, float v) { const float t = v * .5f - .25f; return vec2{lerp(front(t), F, u), t}; }, 2, n(18));
    region(m, B, [&](float u, float v) { const float t = v * .5f - .25f; return vec2{lerp(A, back(t), u), t}; }, 2, n(18));
    m.st = burnt;
    cap(m, B, -6.6f, -1, n(36));
    m.st = glass;
    region(m, B, [&](float u, float v) { const float t = v * .5f - .25f; return vec2{lerp(back(t), front(t), u), t}; }, n(22), n(20));
    m.st = dark;
    region(m, B, [&](float u, float v) { const float t = v * .5f - .25f; return vec2{front(t) + (u - .8f) * .07f, t}; }, 1, n(20), .008f);
    region(m, B, [&](float u, float v) { const float t = v * .5f - .25f; return vec2{back(t) + (u - .2f) * .08f, t}; }, 1, n(20), .008f);
    region(m, B, [&](float u, float v) { const float t = v * .5f - .25f; return vec2{4.36f + (u - .5f) * .07f - .22f * powf(fabsf(t) * 4, 2), t}; }, 1, n(20), .008f);
    for (float k : {-1.f, 1.f}) skin(m, B, A + .28f, F - .40f, k * .243f, k * .258f, n(12), 1, .009f);
    m.cyl({7.38f, 1.64f, 0}, {7.62f, 1.64f, 0}, .014f, .006f, 6);
    // cockpit
    const vec3 hip = s.seat;
    m.st = S(0x2b2f33, M_PLAIN, .9f);
    if (b.hi) skin(m, B, A, F, .25f, .75f, 12, 12, -.022f);
    cap(m, B, A, 1, n(36), .05f);
    cap(m, B, F, -1, n(36), .05f);
    deck(B, A, hip.x - .34f, 5);
    deck(B, hip.x + .76f, F, 4);
    m.bbox({hip.x - .36f, 1.32f, -.30f}, {hip.x + .95f, 1.345f, .30f});
    for (float k : {-1.f, 1.f}) m.bbox({hip.x - .30f, 1.60f, k > 0 ? .25f : -.45f}, {hip.x + .72f, 1.86f, k > 0 ? .45f : -.25f});
    seatPilot(1.345f, 2.60f, {hip.x + .40f, hip.y + .17f, 0}, .045f, .1f);
    stick(b.o.helm, 1.345f);
    panel({hip.x + .74f, 1.94f, 0}, .36f, .17f, 2, 4);
    if (b.hi) {  // head-up display
      m.st = S(0x7fa890, M_PANE, .05f);
      m.quad({hip.x + .80f, 2.15f, -.09f}, {hip.x + .80f, 2.15f, .09f}, {hip.x + .68f, 2.30f, .09f}, {hip.x + .68f, 2.30f, -.09f});
    }
    {  // ejection seat
      const float rec = .30f;
      const vec3 up{-sinf(rec), cosf(rec), 0}, r0 = hip + vec3{-.19f, -.06f, 0};
      m.st = S(0x24272a, M_PLAIN, .7f);
      m.roundBox({hip.x + .08f, hip.y - .13f, 0}, {.24f, .055f, .20f}, .03f);
      strut(m, r0 - up * .12f, r0 + up * .66f, .055f, .20f);
      m.st = S(0x3f4a3a, M_CLOTH, .9f);
      strut(m, r0 + up * .08f + vec3{.05f, 0, 0}, r0 + up * .52f + vec3{.05f, 0, 0}, .025f, .16f);
      m.st = S(0x2e332c, M_PLAIN, .7f);
      m.roundBox(r0 + up * .80f, {.06f, .10f, .14f}, .03f);
      m.st = S(0xd8b21c, M_PLAIN, .5f);
      for (float z : {-.06f, .06f}) m.cyl(r0 + up * .91f + vec3{.03f, 0, z}, r0 + up * .97f + vec3{.06f, 0, z}, .011f, .011f, 6);
    }
    // engines
    MB glow(&b.o.lit[LT_BRAKE]);
    for (float k : {-1.f, 1.f}) {
      const vec3 c{0, 1.75f, k * .46f};
      const AirBody N = AirBody::tube(c, {{-7.42f, .325f}, {-7.0f, .395f}, {-6.6f, .425f}, {-6.2f, .43f}}), I = AirBody::tube(c, {{-7.42f, .312f}, {-7.0f, .35f}, {-6.5f, .30f}});
      const int petals = b.hi ? 16 : 6;
      for (int i = 0; i < petals; i++) {
        m.st = i & 1 ? burnt : hot;
        skin(m, N, -7.42f, -6.92f, (i + .04f) / petals, (i + .96f) / petals, n(5), 2, i & 1 ? .006f : 0);
      }
      m.st = burnt;
      skin(m, N, -7.40f, -6.2f, -.5f, .5f, n(6), n(32), -.004f);
      skin(m, N, -6.92f, -6.2f, -.5f, .5f, n(4), n(32));
      m.st = dark;
      ring(m, N, -6.90f, -.5f, .5f, .05f, n(32), .012f);
      m.st = S(0x2a2624, M_METAL, .6f, 0, .4f);
      skin(m, I, -7.42f, -6.5f, -.5f, .5f, n(8), n(28), -.002f);
      m.st = S(0x16130f, M_PLAIN, .9f);
      cap(m, I, -6.52f, -1, n(28));
      m.st = burnt;
      if (b.hi)
        for (int i = 0; i < 12; i++) {
          const float a = TAU * i / 12;
          const vec3 r{0, cosf(a), sinf(a)}, q = cross(r, vec3{1, 0, 0}) * .018f, p{-6.535f, c.y, c.z};
          m.quadFacing(p + r * .06f - q, p + r * .06f + q, p + r * .28f + q * 2.2f, p + r * .28f - q * 2.2f, {-1, 0, 0});
        }
      m.cyl({-6.72f, c.y, c.z}, {-6.52f, c.y, c.z}, .015f, .075f, seg(12));
      glow.st = S(0xff7a24, M_GLOW, .4f, .7f);
      cap(glow, I, -6.60f, -1, 28, .02f);
      glow.st = S(0xffd9a0, M_GLOW, .4f, 1);
      cap(glow, I, -6.615f, -1, 28, .42f);
      glow.st = S(0xc8481a, M_GLOW, .4f, .35f);
      skin(glow, I, -7.02f, -6.60f, -.5f, .5f, 4, 28, -.006f);
      // intakes along the flanks
      AirBody D;
      D.z0 = k * .92f;
      D.w = {{-3.4f, .06f}, {-2, .24f}, {0, .31f}, {2.1f, .30f}};
      D.top = {{-3.4f, 1.96f}, {.3f, 1.97f}, {1.0f, 1.93f}, {2.1f, 1.925f}};  // aft of the lip inside the wing
      D.bot = {{-3.4f, 1.34f}, {-1, 1.18f}, {2.1f, 1.20f}};
      D.mid = {{0, 1.60f}};
      D.e = {{0, .50f}};
      auto lip = [&](float t) { return 1.86f + .20f * cosf(TAU * t); };
      auto duct = [&](float x0, float t0, float t1, int nv, float off) {
        region(m, D, [&](float u, float v) { const float t = lerp(t0, t1, v); return vec2{lerp(x0, lip(t), u), t}; }, off < 0 ? 2 : n(12), nv, off);
      };
      m.st = top;
      duct(-3.4f, -.25f, .25f, n(14), 0);
      m.st = under;
      duct(-3.4f, .25f, .75f, n(14), 0);
      m.st = S(0xb8bcbc, M_PLAIN, .6f);
      duct(.9f, -.5f, .5f, n(28), -.04f);
      m.st = S(0x060707, M_PLAIN, .95f);
      cap(m, D, .95f, 1, n(28), .02f);
      m.st = dark;
      region(m, D, [&](float u, float v) { const float t = v - .5f; return vec2{lip(t) - .05f * (1 - u), t}; }, 1, n(28), .006f);
      // wing with its root extension
      const AirWing X{{0, 1.99f, 0}, {0, 0, k}, {0, 1, 0}, {{.5f, 3.5f}, {.72f, 2.9f}, {.98f, 1.95f}, {1.25f, 1.15f}, {1.5f, .95f}}, {{.5f, -2.9f}, {1.5f, -2.9f}}, {{.5f, .012f}, {1.5f, .022f}}};
      wing(X, .60f, 1.5f, 10, top, under);
      const AirWing W{{0, 1.99f, 0}, norm(vec3{0, -.035f, k}), {0, 1, 0}, {{0, 1.25f}, {1.1f, 1.02f}, {4.9f, -1.30f}}, {{0, -2.75f}, {1.1f, -2.75f}, {4.9f, -2.62f}}, {{0, .045f}, {4.9f, .042f}}};
      wing(W, .9f, 4.9f, 10, top, under);
      flap(W, 1.25f, 3.05f, .74f);
      flap(W, 3.12f, 4.75f, .72f);
      if (b.hi) {
        m.st = seam;
        for (float up : {1.f, -1.f}) {
          along(W, up, .125f, .131f, 1.3f, 4.75f, 8, .004f);
          along(W, up, .012f, .72f, 3.40f, 3.41f, 1, .004f);
        }
      }
      m.st = navy;
      for (float up : {1.f, -1.f}) along(W, up, .015f, .985f, 4.55f, 4.72f, 1, .006f);
      if (k < 0) {  // stars on the left wing above and the right wing below, as the navy has them
        m.st = S(vec3{1, 1, 1}, M_SIGN, .5f);
        foil(m, W, 1, [&](float u, float v) { const float z = lerp(3.95f, 2.65f, u); return vec2{z, W.chordAt(z, lerp(-1.75f, -1.10f, v))}; }, n(8), n(6), .010f, &tStar);
      } else {
        m.st = S(vec3{1, 1, 1}, M_SIGN, .5f);
        foil(m, W, -1, [&](float u, float v) { const float z = lerp(3.95f, 2.65f, u); return vec2{z, W.chordAt(z, lerp(-1.75f, -1.10f, v))}; }, n(8), n(6), .010f, &tStar);
      }
      // rail and missile on the tip
      const float ty = W.at(4.9f, .5f, 0).y, tz = W.at(4.9f, .5f, 0).z;
      m.st = dark;
      m.box({-1.75f, ty, tz + k * .035f}, {.85f, .045f, .035f});
      missile({-1.55f, ty, tz + k * .145f}, 1.35f, .062f, white, dark);
      navLight({-1.40f, ty + .055f, tz + k * .02f}, k);
      // pylon and rocket pod
      const float py = 1.24f, pz = k * 3.f;
      m.st = under;
      const float drop = W.at(3, .4f, -1).y + .03f - py;
      const AirWing Y{{0, py + drop, pz}, {0, -1, 0}, {0, 0, 1}, {{0, -.25f}, {drop, -.05f}}, {{0, -1.95f}, {drop, -1.75f}}, {{0, .07f}, {drop, .06f}}};
      wing(Y, 0, drop - .15f, 3, under, under);
      const AirBody P = AirBody::tube({0, py, pz}, {{-2.1f, .13f}, {-1.75f, .205f}, {.35f, .205f}, {.62f, .185f}});
      m.st = S(0x6c7466, M_PLAIN, .55f);
      skin(m, P, -2.1f, .62f, -.5f, .5f, n(10), n(22));
      m.st = black;
      cap(m, P, -2.1f, -1, n(22));
      m.st = dark;
      cap(m, P, .62f, 1, n(22));
      m.st = gold;
      ring(m, P, .22f, -.5f, .5f, .06f, n(22), .005f);
      if (b.hi)
        for (int i = 0; i < 7; i++) {
          const float a = TAU * i / 6;
          const vec3 q = vec3{.615f, py, pz} + (i < 6 ? vec3{0, cosf(a), sinf(a)} * .112f : vec3{0, 0, 0});
          m.st = black;
          m.cyl(q, q + vec3{.012f, 0, 0}, .042f, .042f, 10);
          m.st = S(0x7a7f6a, M_PLAIN, .5f);
          m.cyl(q, q + vec3{.045f, 0, 0}, .030f, .008f, 8);
        }
      // tailplanes and fins
      const AirWing H{{0, 1.72f, 0}, norm(vec3{0, -.03f, k}), {0, 1, 0}, {{.8f, -4.75f}, {2.85f, -6.25f}}, {{.8f, -6.85f}, {1.1f, -6.95f}, {2.85f, -7.25f}}, {{.8f, .05f}, {2.85f, .04f}}};
      wing(H, .8f, 2.85f, 8, top, under);
      const vec3 lean = norm(vec3{0, 1, k * .34f});
      const AirWing V{{0, 2.05f, k * .74f}, lean, cross(lean, vec3{1, 0, 0}) * 1.f, {{0, -2.95f}, {.35f, -3.42f}, {2.25f, -4.95f}}, {{0, -5.75f}, {.35f, -5.72f}, {2.25f, -5.98f}}, {{0, .045f}, {2.25f, .04f}}};
      wing(V, 0, 2.25f, 10, top, top);
      m.st = navy;
      for (float up : {1.f, -1.f}) along(V, up, .012f, .985f, 1.55f, 2.10f, 3, .005f);
      m.st = gold;
      for (float up : {1.f, -1.f}) along(V, up, .012f, .985f, 1.47f, 1.53f, 1, .005f);
      flap(V, .55f, 1.42f, .70f);
      for (float up : {1.f, -1.f}) {  // the squadron's claw, upright and readable from either side
        m.st = S(vec3{1, 1, 1}, M_SIGN, .5f);
        const bool right = V.T.z * up > 0;
        foil(m, V, up, [&](float u, float v) { const float z = lerp(.62f, 1.40f, v); return vec2{z, V.chordAt(z, right ? lerp(-5.02f, -4.24f, u) : lerp(-4.24f, -5.02f, u))}; }, n(6), n(6), .009f, &tFin);
      }
      m.st = S(0x2a2c2e, M_PLAIN, .5f);  // gun ports and vents
      m.box({6.05f, 1.86f, k * .20f}, {.16f, .10f, .018f});
      if (b.hi)
        for (int i = 0; i < 4; i++) m.box({.2f - i * .16f, 2.0f, k * (1.235f + .001f * i)}, {.05f, .035f, .012f});
    }
    beacon({-1.9f, 2.34f, 0});
    // seams, prints, hook
    if (b.hi) {
      m.st = seam;
      for (float x : {-5.6f, -4.1f, -2.3f, -.6f, .8f}) ring(m, B, x, -.12f, .12f, .010f, 12);
      for (float x : {5.55f, 6.45f}) ring(m, B, x, -.5f, .5f, .010f, 40);
      for (float x : {2.0f}) ring(m, B, x, .27f, .73f, .010f, 20);
      for (float t : {-.075f, .075f}) skin(m, B, -6.3f, 1.4f, t - .0012f, t + .0012f, 30, 1, .0045f);
    }
    print(B, 5.42f, 6.12f, 1.60f, .24f, tNumber, .010f);
    print(B, 2.35f, 3.75f, 1.72f, .20f, tName, .010f);
    for (float z = 0; z < 5; z++) {
      m.st = (int)z & 1 ? white : black;
      m.cyl({-4.6f - z * .36f, 1.13f + z * .012f, 0}, {-4.96f - z * .36f, 1.142f + z * .012f, 0}, .032f, .032f, n(8), (int)z == 4);
    }
    m.st = steel;
    m.box({-6.46f, 1.17f, 0}, {.07f, .05f, .06f});
    // undercarriage and its open doors
    MB g(&b.o.part[VP_BUMP_R]);
    for (float k : {-1.f, 1.f}) {
      const vec3 hub{s.axR, .36f, k * s.track};
      g.st = white;
      g.cyl({s.axR + .35f, 1.30f, k * .80f}, {s.axR + .16f, .62f, k * (s.track - .22f)}, .075f, .065f, seg(12));
      g.cyl({s.axR + .16f, .62f, k * (s.track - .22f)}, {s.axR, .36f, k * (s.track - .20f)}, .055f, .05f, seg(10));
      g.cyl({s.axR + .95f, 1.25f, k * .72f}, {s.axR + .20f, .72f, k * (s.track - .24f)}, .034f, .034f, seg(8));
      g.st = steel;
      g.cyl({s.axR, .36f, k * (s.track - .24f)}, {s.axR, .36f, k * (s.track - .14f)}, .05f, .05f, seg(8), false);
      wheel(g, hub, .36f, .24f, white);
      wheel(g, {s.axF, .27f, k * .17f}, .27f, .14f, white);
      g.st = under;
      g.quad({s.axR - .55f, 1.20f, k * 1.04f}, {s.axR + .75f, 1.20f, k * 1.04f}, {s.axR + .65f, .78f, k * 1.16f}, {s.axR - .40f, .78f, k * 1.16f});
      g.quad({s.axF - .75f, 1.20f, k * .22f}, {s.axF + .25f, 1.24f, k * .22f}, {s.axF + .20f, .92f, k * .33f}, {s.axF - .70f, .90f, k * .33f});
    }
    g.st = white;
    g.cyl({s.axF - .05f, 1.30f, 0}, {s.axF, .52f, 0}, .065f, .058f, seg(12));
    g.cyl({s.axF, .55f, 0}, {s.axF, .24f, 0}, .042f, .042f, seg(8));
    g.cyl({s.axF - .85f, 1.24f, 0}, {s.axF - .02f, .70f, 0}, .032f, .032f, seg(8));
    g.st = steel;
    g.cyl({s.axF, .27f, -.12f}, {s.axF, .27f, .12f}, .04f, .04f, seg(8), false);
    g.st = S(0xf4f0dc, M_GLOW, .2f, .35f);
    g.cyl({s.axF + .06f, .86f, 0}, {s.axF + .12f, .86f, 0}, .065f, .07f, seg(12));
  }
  // ---- 3. light helicopter: two blades, skids, four seats; the police fly the same one ----
  // The fuselage is white car paint, so the tint of the instance colours it. Meshes besides the body: VP_BUMP_F the rotor's hub, VP_TRUNK its blades, VP_HOOD
  // their blur (around HELI_MAST), VP_DOOR_FL the tail rotor, VP_DOOR_FR its blur (around HELI_TAIL), VP_DOOR_RL the lettering of the civil ones and
  // VP_DOOR_RR lettering and searchlight of the police.
  void rotorBlades(MB &d, float R_, float root, float chord, float thick, Finish blade, Finish tip) {  // turns about y, towards +x at +z
    for (int k = 0; k < 2; k++) {
      const mat4 X = d.X;
      d.X = X * mQuat(qaxis({0, 1, 0}, k * PI));
      const AirWing W{{0, 0, 0}, {0, 0, 1}, {0, 1, 0}, {{0, chord * .30f}}, {{0, -chord * .70f}}, {{0, thick}}};
      for (int part = 0; part < 2; part++) {
        d.st = part ? tip : blade;
        const float s0 = part ? R_ * .94f : root, s1 = part ? R_ : R_ * .94f;
        for (float up : {1.f, -1.f})
          patch(d, [&](float s_, float c_) { return W.at(s_, c_, up); }, [&](float u, float v) { return vec2{lerp(s0, s1, u), .5f - .5f * cosf(PI * v)}; }, part ? 1 : n(6), n(8),
                W.at((s0 + s1) * .5f, .5f, 0));
        const float e = part ? s1 : s0;
        patch(d, [&](float c_, float k_) { return lerp(W.at(e, c_, -1), W.at(e, c_, 1), sat(k_)); }, [](float u, float v) { return vec2{.5f - .5f * cosf(PI * u), v}; }, n(8), 1,
              W.at((s0 + s1) * .5f, .5f, 0));
      }
      d.X = X;
    }
  }
  void rotorBlur(MB &d, float r0, float R_, float wide) {  // seen while it spins: a smear behind each blade, from above and below
    d.st = S(0x2a2c2e, M_PANE, .5f);
    for (int k = 0; k < 2; k++)
      for (int i = 0; i < 6; i++) {
        const float a0 = k * PI + (i - 3) * wide / 3, a1 = a0 + wide / 3;
        const vec3 p{sinf(a0), 0, cosf(a0)}, q{sinf(a1), 0, cosf(a1)};
        d.quad(p * r0, p * R_, q * R_, q * r0);
      }
  }
  void spine(const AirBody &B, float x0, float x1, float half, int nu, float off) {  // a strip along the top, as wide at one end as at the other
    region(m, B,
           [&](float u, float v) {
             const float x = lerp(x0, x1, u), z = (v * 2 - 1) * half / spl(B.w, x);
             return vec2{x, asinf(sgn(z) * powf(std::min(1.f, fabsf(z)), 1 / spl(B.e, x))) / TAU};
           },
           nu, 2, off);
  }
  void helicopter(vec4 tName, vec4 tReg, vec4 tPolice, vec4 tUnit) {
    const Finish paint = S(0xffffff, M_CARPAINT, .26f), cream = S(0xeae4d4, M_PLAIN, .32f), gold = S(0xc98a22, M_PLAIN, .32f), tan = S(0x8a7558, M_CLOTH, .9f),
                 smoked = S(0x10181d, M_METAL, .08f, 0, .5f), dark = S(0x24272b, M_METAL, .45f, 0, .4f);
    AirBody B;
    B.w = {{-5.3f, .085f}, {-4, .125f}, {-2.7f, .185f}, {-2, .27f}, {-1.3f, .49f}, {-.6f, .74f}, {.2f, .87f}, {1.1f, .90f}, {2, .87f}, {2.7f, .76f}, {3.3f, .56f}, {3.7f, .34f}, {3.88f, .17f}, {3.94f, .03f}};
    B.top = {{-5.3f, 1.985f}, {-4, 1.975f}, {-2.7f, 1.985f}, {-2, 2.01f}, {-1.3f, 2.05f}, {-.5f, 2.08f}, {.4f, 2.10f}, {1.5f, 2.10f}, {1.9f, 2.05f}, {2.5f, 1.84f}, {3, 1.56f}, {3.4f, 1.30f}, {3.7f, 1.09f}, {3.88f, .96f}, {3.94f, .89f}};
    B.bot = {{-5.3f, 1.815f}, {-4, 1.725f}, {-2.7f, 1.60f}, {-2, 1.44f}, {-1.3f, 1.08f}, {-.6f, .70f}, {.2f, .56f}, {1.5f, .53f}, {2.6f, .55f}, {3.2f, .61f}, {3.6f, .70f}, {3.88f, .80f}, {3.94f, .87f}};
    B.mid = {{-5.3f, 1.90f}, {-2.7f, 1.79f}, {-1.3f, 1.52f}, {-.5f, 1.34f}, {.4f, 1.27f}, {2.1f, 1.25f}, {2.8f, 1.14f}, {3.4f, .98f}, {3.94f, .88f}};
    B.e = {{-5.3f, 1}, {-2, .90f}, {-.6f, .70f}, {.8f, .60f}, {2.1f, .66f}, {3.1f, .86f}, {3.9f, 1}};
    const float A = -.52f, F = 3.46f;  // the cabin
    m.st = paint;
    skin(m, B, -5.3f, A, -.5f, .5f, n(18), n(32));
    skin(m, B, F, 3.94f, -.5f, .5f, n(7), n(32));
    skin(m, B, A, F, .25f, .75f, n(20), n(16));
    cap(m, B, -5.3f, -1, n(32));
    m.st = liner;
    cap(m, B, A, 1, n(32), .05f);
    cap(m, B, F, -1, n(32), .05f);
    // roof, pillars, doors; the last stretch is the windscreen
    const float side = .105f, X[] = {A, -.38f, .52f, .66f, 1.92f, 2.04f, F};
    auto upper = [&](float x0, float x1, float t0, float t1, bool g, int nu, int nv) {
      m.st = g ? glass : paint;
      skin(m, B, x0, x1, t0, t1, nu, nv, g ? -.008f : 0);
      if (!g && b.hi) {
        m.st = liner;
        skin(m, B, x0, x1, t0, t1, nu, nv, -.02f);
      }
    };
    for (int i = 0; i < 6; i++) {
      const bool screen = i == 5, win = i == 1 || i == 3;
      const int nu = std::max(1, n(screen ? 12 : i & 1 ? 5 : 1));
      if (screen)
        upper(X[i], X[i + 1], -.25f, .25f, true, nu, n(20));
      else {
        upper(X[i], X[i + 1], -side, side, false, nu, n(8));
        for (float k : {-1.f, 1.f}) upper(X[i], X[i + 1], k * side, k * .25f, win, nu, n(6));
      }
    }
    m.st = paint;
    spine(B, 2.03f, F + .02f, .022f, n(12), .007f);  // the post in the middle of the windscreen
    ring(m, B, F + .01f, -.25f, .25f, .05f, n(20), .0085f);
    band(m, B, {{0, 1.225f}, {2.1f, 1.225f}, {2.8f, 1.115f}, {3.4f, .955f}}, {{0, 1.275f}, {2.1f, 1.275f}, {2.8f, 1.165f}, {3.4f, 1.005f}}, A, F, n(16), .006f);
    for (float k : {-1.f, 1.f}) {  // chin windows at the pilots' feet
      m.st = smoked;
      region(m, B, [&](float u, float v) { const float x = lerp(2.72f, 3.52f, u); return vec2{x, k * lerp(.285f + .02f * u, lerp(.405f, .385f, u), v)}; }, n(8), n(5), .005f);
    }
    // the inside
    m.st = liner;
    if (b.hi) skin(m, B, A, F, .25f, .75f, 12, 12, -.025f);
    m.bbox({-.35f, .70f, -.52f}, {2.95f, .735f, .52f});
    const vec3 hip = s.seat;
    for (float z : {-1.f, 1.f}) b.seat(b.o.body, {hip.x, hip.y, z * fabsf(hip.z)}, .215f, tan, .24f, .27f);
    if (b.hi) b.bench(b.o.body, {hip.x - 1.14f, hip.y + .02f, 0}, .60f, tan, .26f, .25f);
    seatPilot(.735f, 2.05f, {hip.x + .40f, hip.y + .17f, hip.z}, .045f, .1f);
    for (float z : {-1.f, 1.f}) {
      stick({hip.x + .40f, hip.y + .17f, z * fabsf(hip.z)}, .735f);
      m.st = black;  // the collective, left of each seat
      if (b.hi) m.cyl({hip.x - .10f, .80f, z * fabsf(hip.z) - .27f}, {hip.x + .30f, 1.02f, z * fabsf(hip.z) - .27f}, .014f, .020f, 8);
    }
    panel({hip.x + 1.02f, 1.20f, 0}, .36f, .15f, 2, 5);
    m.st = black;
    m.box({hip.x + 1.08f, .89f, 0}, {.06f, .157f, .14f});  // the pedestal it stands on
    // paint: a cream sweep from the nose up along the boom with a thin gold one under it
    m.st = cream;
    band(m, B, {{-5.2f, 1.87f}, {-2.7f, 1.74f}, {-1.3f, 1.34f}, {0, .80f}, {2.4f, .755f}, {3.8f, .855f}}, {{-5.2f, 1.945f}, {-2.7f, 1.87f}, {-1.3f, 1.50f}, {0, .93f}, {2.4f, .865f}, {3.8f, .895f}}, -5.15f, 3.8f, n(34), .0095f);
    m.st = gold;
    band(m, B, {{-5.2f, 1.845f}, {-2.7f, 1.69f}, {-1.3f, 1.27f}, {0, .735f}, {2.4f, .705f}, {3.8f, .835f}}, {{-5.2f, 1.857f}, {-2.7f, 1.716f}, {-1.3f, 1.31f}, {0, .775f}, {2.4f, .732f}, {3.8f, .847f}}, -5.15f, 3.8f, n(34), .0095f);
    if (b.hi)
      for (float k : {-1.f, 1.f}) {  // doors: gaps, handles, hinges
        m.st = seam;
        for (float x : {-.45f, .59f, 1.98f}) skin(m, B, x - .005f, x + .005f, k * .258f, k * .385f, 1, 8, .0135f);
        skin(m, B, -.45f, 1.98f, k * .384f, k * .3865f, 12, 1, .0135f);
        m.st = steel;
        for (float x : {.44f, .78f}) {
          const vec3 h = B.at(x, k * .272f);
          m.box(h + vec3{0, 0, k * .020f}, {.065f, .013f, .010f});
        }
      }
    // engine on the roof: cowling, intakes, grilles, two exhausts
    AirBody E;
    E.w = {{-2.0f, .12f}, {-1.5f, .27f}, {-.7f, .41f}, {.3f, .45f}, {1.0f, .40f}, {1.5f, .25f}, {1.74f, .06f}};
    E.top = {{-2.0f, 2.03f}, {-1.5f, 2.25f}, {-.7f, 2.47f}, {.3f, 2.57f}, {1.0f, 2.52f}, {1.5f, 2.27f}, {1.74f, 2.06f}};
    E.bot = {{0, 1.90f}};
    E.mid = {{0, 1.97f}};
    E.e = {{-2, .9f}, {0, .66f}, {1.7f, .9f}};
    m.st = paint;
    skin(m, E, -2.0f, 1.74f, -.25f, .25f, n(20), n(18));
    for (float k : {-1.f, 1.f}) {
      m.st = black;
      region(m, E, [&](float u, float v) { const float a = TAU * u, r = v; return vec2{.98f + .17f * r * cosf(a), k * (.155f + .038f * r * sinf(a))}; }, n(16), 1, .007f);
      m.st = steel;
      if (b.hi)
        region(m, E, [&](float u, float v) { const float a = TAU * u, r = lerp(1.f, 1.16f, v); return vec2{.98f + .17f * r * cosf(a), k * (.155f + .038f * r * sinf(a))}; }, 20, 1, .011f);
      if (b.hi) {
        m.st = seam;
        for (int i = 0; i < 6; i++) skin(m, E, -.48f + i * .11f, -.43f + i * .11f, k * .135f, k * .20f, 1, 4, .006f);
        skin(m, E, .44f, .45f, k * .04f, k * .24f, 1, 8, .006f);
      }
      const vec3 a{-.92f, 2.28f, k * .20f}, e{-1.26f, 2.64f, k * .27f}, d = norm(e - a);
      m.st = steel;
      m.cyl(a, e, .088f, .10f, seg(14), false);
      m.st = black;
      m.cyl(e - d * .02f, e + d * .004f, .092f, .092f, seg(14));
    }
    m.st = seam;
    if (b.hi) spine(E, -1.7f, 1.5f, .005f, 20, .006f);
    // mast and swashplate; the hub turns above them
    m.st = dark;
    m.cyl({HELI_MAST.x, 2.50f, 0}, {HELI_MAST.x, HELI_MAST.y - .06f, 0}, .062f, .055f, seg(12), false);
    m.cyl({HELI_MAST.x, 2.52f, 0}, {HELI_MAST.x, 2.62f, 0}, .19f, .13f, seg(16));
    m.st = steel;
    m.cyl({HELI_MAST.x, 2.70f, 0}, {HELI_MAST.x, 2.735f, 0}, .15f, .15f, seg(16));
    {
      MB h(&b.o.part[VP_BUMP_F]), r(&b.o.part[VP_TRUNK]), blur(&b.o.part[VP_HOOD]);
      const float R_ = HELI_ROTOR;
      h.st = dark;
      h.cyl({0, -.09f, 0}, {0, .08f, 0}, .10f, .085f, seg(14));
      h.ball({0, .08f, 0}, {.085f, .05f, .085f}, seg(12), seg(6));
      h.box({0, 0, 0}, {.075f, .035f, .46f});
      if (b.hi)
        for (float k : {-1.f, 1.f}) {
          h.st = steel;
          h.cyl({k * .125f, -.27f, 0}, {k * .125f, .02f, k * .16f}, .013f, .013f, 6);  // pitch links
          h.cyl({0, .03f, k * .38f}, {0, .052f, k * .38f}, .030f, .030f, 8);
          h.cyl({0, .03f, k * .44f}, {0, .052f, k * .44f}, .022f, .022f, 8);
        }
      rotorBlades(r, R_, .36f, .34f, .11f, S(0x1d2023, M_METAL, .5f, 0, .2f), S(0xd8a91c, M_PLAIN, .5f));
      rotorBlur(blur, .5f, R_, .42f);
    }
    // tail: fins, stabilizer with end plates, skid, rotor on the left
    const AirWing V{{0, 1.90f, 0}, {0, 1, 0}, {0, 0, 1}, {{0, -4.48f}, {1.05f, -5.16f}, {1.16f, -5.34f}}, {{0, -5.36f}, {1.05f, -5.78f}, {1.16f, -5.76f}}, {{0, .11f}, {1.16f, .08f}}},
        U{{0, 1.88f, 0}, {0, -1, 0}, {0, 0, 1}, {{0, -4.66f}, {.66f, -5.14f}, {.74f, -5.24f}}, {{0, -5.34f}, {.66f, -5.56f}, {.74f, -5.53f}}, {{0, .11f}, {.74f, .08f}}};
    wing(V, 0, 1.16f, 8, paint, paint, .15f);
    wing(U, 0, .74f, 5, paint, paint, .1f);
    m.st = cream;
    for (float up : {1.f, -1.f}) along(V, up, .015f, .985f, .72f, .98f, 3, .005f);
    m.st = gold;
    for (float up : {1.f, -1.f}) along(V, up, .015f, .985f, .64f, .69f, 1, .005f);
    for (float k : {-1.f, 1.f}) {
      const AirWing H{{0, 1.86f, 0}, {0, 0, k}, {0, 1, 0}, {{0, -3.26f}, {1.02f, -3.36f}}, {{0, -3.78f}, {1.02f, -3.76f}}, {{0, .12f}}};
      wing(H, .05f, 1.02f, 4, paint, paint);
      const AirWing P{{0, 1.60f, k * 1.04f}, {0, 1, 0}, {0, 0, 1}, {{0, -3.28f}, {.62f, -3.46f}}, {{0, -3.78f}, {.62f, -3.90f}}, {{0, .07f}}};
      wing(P, 0, .62f, 3, paint, paint);
      const vec3 q = P.at(0, .5f, 0);
      m.st = paint;
      patch(m, [&](float c, float j) { return lerp(P.at(0, c, -1), P.at(0, c, 1), sat(j)); }, [](float u, float v) { return vec2{.5f - .5f * cosf(PI * u), v}; }, n(8), 1, q + vec3{0, .1f, 0});
      navLight({-3.42f, 1.86f, k * 1.085f}, k);
    }
    m.st = steel;
    m.cyl({-5.06f, 1.28f, 0}, {-5.62f, 1.02f, 0}, .018f, .016f, seg(8));
    m.st = dark;
    m.cyl({HELI_TAIL.x, HELI_TAIL.y, .02f}, {HELI_TAIL.x, HELI_TAIL.y, HELI_TAIL.z + .03f}, .060f, .040f, seg(12));
    {
      MB t(&b.o.part[VP_DOOR_FL]), blur(&b.o.part[VP_DOOR_FR]);
      t.X = blur.X = mQuat(qaxis({1, 0, 0}, PI / 2));  // turns about z
      t.st = dark;
      t.cyl({0, -.045f, 0}, {0, .045f, 0}, .055f, .055f, seg(10));
      rotorBlades(t, .80f, .04f, .145f, .12f, S(0x2a2d30, M_METAL, .5f, 0, .2f), S(0xc8301c, M_PLAIN, .5f));
      rotorBlur(blur, .1f, .80f, .9f);
    }
    beacon({-5.50f, 3.10f, 0});
    // skids on two bent cross tubes, with steps
    MB g(&b.o.part[VP_BUMP_R]);
    for (float k : {-1.f, 1.f}) {
      const float z = k * s.track;
      g.st = dark;
      g.tube({{-1.15f, .05f, z}, {2.45f, .05f, z}, {2.78f, .11f, z}, {3.0f, .27f, z}}, .046f, seg(10));
      for (float x : {s.axR, s.axF - .3f}) {
        g.st = dark;
        g.tube({{x, .05f, z}, {x, .31f, z * .95f}, {x, .51f, z * .77f}, {x, .62f, z * .46f}}, .040f, seg(10));
      }
      if (b.hi) {
        g.st = black;
        g.box({1.15f, .33f, z * .985f}, {.42f, .012f, .07f});
        g.cyl({.80f, .08f, z}, {.80f, .33f, z}, .014f, .014f, 6, false);
        g.cyl({1.50f, .08f, z}, {1.50f, .33f, z}, .014f, .014f, 6, false);
      }
    }
    m.st = S(0xf4f0dc, M_GLOW, .2f, .35f);  // landing light under the nose
    m.cyl({3.02f, .60f, 0}, {3.05f, .49f, 0}, .085f, .085f, seg(14));
    if (b.hi) {
      m.st = steel;
      m.cyl({3.90f, .89f, 0}, {4.14f, .89f, 0}, .012f, .009f, 6);  // pitot tube
      m.st = black;
      for (float x : {-2.9f, -2.2f}) m.cyl({x, 1.99f, 0}, {x - .10f, 2.30f, 0}, .008f, .005f, 5);
      m.st = seam;
      for (float x : {-4.45f, -2.35f, -1.2f}) ring(m, B, x, -.5f, .5f, .010f, 40, .0135f);
    }
    // lettering: meshes of their own, so that either livery goes on the same fuselage
    Mesh *const body = m.out;
    m.out = &b.o.part[VP_DOOR_RL];
    print(B, .74f, 1.84f, 1.045f, .19f, tName, .0135f);
    print(B, -1.78f, -.96f, 1.80f, .16f, tReg, .0175f);
    m.out = &b.o.part[VP_DOOR_RR];
    print(B, .74f, 1.84f, 1.050f, .27f, tPolice, .0180f);
    print(B, -1.64f, -1.10f, 1.80f, .18f, tUnit, .0220f);
    m.st = dark;
    m.cyl({2.30f, .56f, 0}, {2.30f, .40f, 0}, .035f, .035f, seg(8));
    m.cyl({2.16f, .37f, 0}, {2.44f, .27f, 0}, .15f, .18f, seg(18));
    m.st = S(0xfff4d8, M_GLOW, .5f, 5);
    m.cyl({2.44f, .27f, 0}, {2.452f, .2657f, 0}, .165f, .165f, seg(18));
    m.out = body;
  }
  void missile(vec3 c, float half, float r, Finish body, Finish nose) {
    const AirBody M = AirBody::tube(c, {{c.x - half, r * .9f}, {c.x + half * .82f, r}, {c.x + half * .94f, r * .75f}, {c.x + half, .006f}});
    m.st = body;
    skin(m, M, c.x - half, c.x + half * .82f, -.5f, .5f, n(4), n(12));
    m.st = nose;
    skin(m, M, c.x + half * .82f, c.x + half, -.5f, .5f, n(5), n(12));
    m.st = black;
    cap(m, M, c.x - half, -1, n(12));
    m.st = body;
    for (int i = 0; i < 4; i++) {
      const float a = TAU * (i + .5f) / 4;
      const vec3 q{0, cosf(a), sinf(a)};
      auto at = [&](float x, float d) { return vec3{c.x + x, c.y, c.z} + q * d; };
      m.quad(at(-half + .02f, r * .8f), at(-half + .38f, r * .8f), at(-half + .16f, r * 3.1f), at(-half + .02f, r * 3.1f));
      m.quad(at(half * .55f, r * .8f), at(half * .78f, r * .8f), at(half * .60f, r * 2.4f), at(half * .55f, r * 2.4f));
    }
  }
};
