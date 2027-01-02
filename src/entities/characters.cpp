#define CHAR_NO_WORLD
#include "entities/characters.h"
#include "world/world_kit.h"
#include <array>
#include <mutex>

vec3 ik2(vec3 a, vec3 &c, float l1, float l2, vec3 pole) {  // middle joint of a two-bone limb; clamps the target to reach
  vec3 d = c - a;
  float L = len(d), mx = (l1 + l2) * .999f;
  if (L > mx) {
    c = a + d * (mx / L);
    d = c - a;
    L = mx;
  }
  if (L < 1e-3f) return a + norm(pole) * l1;
  vec3 u = d / L;
  float x = (l1 * l1 - l2 * l2 + L * L) / (2 * L), h = sqrtf(std::max(0.f, l1 * l1 - x * x));
  vec3 p = projPlane(pole, u);
  return a + u * x + norm(p) * h;
}
// Palm direction of a relaxed hand: the thumb side turns to the front of the body.
vec3 restPalm(vec3 fd, vec3 front, vec3 spine, int q) {
  vec3 t = norm(projPlane(front + spine * .45f, fd));
  return q ? cross(t, fd) : cross(fd, t);
}
Skel solveBody(BodyIn b) {
  Skel s;
  vec3 *j = s.j;
  j[J_PELVIS] = b.pelvis;
  j[J_HIPL] = b.pelvis - b.hipR * .095f - b.up * .03f;
  j[J_HIPR] = b.pelvis + b.hipR * .095f - b.up * .03f;
  j[J_CHEST] = b.pelvis + b.spine * .36f;
  vec3 nk = norm(b.spine + b.up * .5f);
  j[J_NECK] = j[J_CHEST] + nk * .145f;
  vec3 hd = norm(nk + b.up * .8f + b.look * .25f);
  j[J_HEAD] = j[J_NECK] + hd * .140f;
  j[J_LOOK] = j[J_HEAD] + b.look * .2f;
  for (int q = 0; q < 2; q++) {  // the shoulder rises with a raised arm
    vec3 sh = j[J_CHEST] + nk * (.085f + b.shrug) + b.shR * (q ? b.shW : -b.shW), &ha = q ? b.haR : b.haL;
    {
      vec3 f = norm(cross(b.spine, b.hipR)), d = ha - b.pelvis;
      float x = dot(d, b.hipR) / (.235f * b.girth), z = dot(d, f) / (.190f * b.girth), y = dot(d, b.spine), r = sqrtf(x * x + z * z);
      if (r < 1 && r > .01f)
        ha += (b.hipR * (x * .235f) + f * (z * .190f)) * (b.girth * (1 / r - 1) * smooth(0, .5f, r) * smooth(-.38f, -.24f, y) * smooth(.45f, .30f, y));
    }  // hands stay outside the clothes
    sh += nk * (.045f * sat(dot(ha - sh, nk) * 2.4f));
    int S0 = q ? J_SHR : J_SHL;
    j[S0] = sh;
    j[S0 + 2] = ha;
    j[S0 + 1] = ik2(sh, j[S0 + 2], UARM, FARM, q ? b.elbR : b.elbL);
    vec3 pm = q ? b.pmR : b.pmL, fd = norm(j[S0 + 2] - j[S0 + 1]);
    if (len(pm) < .01f) pm = restPalm(fd, cross(b.spine, b.shR), b.spine, q) * .07f;
    j[q ? J_PMR : J_PML] = j[S0 + 2] + pm;
    int H = q ? J_HIPR : J_HIPL, T = q ? J_TOER : J_TOEL;
    vec3 an = q ? b.anR : b.anL;
    j[H + 2] = an;
    j[H + 1] = ik2(j[H], j[H + 2], THIGH, SHIN, q ? b.kneeR : b.kneeL);
    j[T] = j[H + 2] + ((q ? b.toeR : b.toeL) - an);
    j[q ? J_SOR : J_SOL] = j[H + 2] - (q ? b.upR : b.upL) * ANKLE;
  }
  return s;
}

// ---- rigid parts ----
// Heads, hair, hats, hands and shoes are modelled once in their own frame (x forward, y up, z right) and stamped with a palette;
// a template vertex stores (palette slot, shade) in its colour.
enum Slot { C_SKIN, C_LIP, C_BROW, C_WHITE, C_IRIS, C_HAIR, C_HAT, C_HAT2, C_SHOE, C_SOLE, C_TRIM, C_LACE, C_TIP, C_N };
static void metres(Mesh &o, size_t from, float u, float v) {  // MB::loft lays its uv from 0 to 1; weave and hair want real lengths
  for (size_t i = from; i < o.v.size(); i++) o.v[i].uv = {o.v[i].uv.x * u, o.v[i].uv.y * v};
}
static vec3 slot(int c, float shade = 1) { return {c / 255.f, shade * (180 / 255.f), 0}; }
static void stamp(MB &m, const Mesh &t, const mat4 &X, const Finish *pal) {
  auto &o = *m.out;
  uint32_t b = (uint32_t)o.v.size();
  o.v.resize(b + t.v.size());
  Vtx *d = &o.v[b];
  for (const Vtx &q : t.v) {
    const Finish &f = pal[q.c[0]];
    float s = q.c[1] / 180.f;
    *d++ = {xform(X, q.p), xdir(X, q.n), q.uv, {MB::b8(f.col.x * s), MB::b8(f.col.y * s), MB::b8(f.col.z * s), 255}, {f.mat, MB::b8(f.rough), 0, MB::b8(f.param)}};
  }
  const size_t k = o.i.size();
  o.i.insert(o.i.end(), t.i.begin(), t.i.end());
  for (uint32_t *i = &o.i[k], *e = i + t.i.size(); i < e; i++) *i += b;
}
static void sheet(Mesh &o, int nu, int nv, const std::function<vec3(float, float)> &P,
                  const std::function<vec3(float, float, vec3)> &C) {  // parametric surface over the unit square
  uint32_t b = (uint32_t)o.v.size();
  const float e = .012f;
  for (int j = 0; j <= nv; j++)
    for (int i = 0; i <= nu; i++) {
      float u = (float)i / nu, v = (float)j / nv;
      vec3 p = P(u, v), du = P(u + e, v) - P(u - e, v), dv = P(u, std::min(1.f, v + e)) - P(u, std::max(0.f, v - e)), n = cross(dv, du);
      if (len(n) < 1e-9f) n = p;
      vec3 c = C(u, v, p);
      Vtx x;
      x.p = p;
      x.n = norm(n);
      x.uv = {u * .8f, v * .5f};
      x.c[0] = MB::b8(c.x);
      x.c[1] = MB::b8(c.y);
      o.v.push_back(x);
    }
  for (int j = 0; j < nv; j++)
    for (int i = 0; i < nu; i++) {
      uint32_t k = b + j * (nu + 1) + i;
      for (uint32_t q : {k, k + nu + 1, k + nu + 2, k, k + nu + 2, k + 1}) o.i.push_back(q);
    }
}
static float curve(const float (*t)[2], int n, float x) {  // smooth lookup in a table of (x, y)
  if (x <= t[0][0]) return t[0][1];
  for (int i = 1; i < n; i++)
    if (x <= t[i][0]) {
      float h = t[i][0] - t[i - 1][0], u = (x - t[i - 1][0]) / h;
      auto sl = [&](int k) { return k <= 0 || k >= n - 1 ? 0.f : (t[k + 1][1] - t[k - 1][1]) / (t[k + 1][0] - t[k - 1][0]); };
      float a = t[i - 1][1], b = t[i][1], ma = i == 1 ? (b - a) / h : sl(i - 1), mb = i == n - 1 ? (b - a) / h : sl(i), u2 = u * u, u3 = u2 * u;
      return a * (2 * u3 - 3 * u2 + 1) + ma * h * (u3 - 2 * u2 + u) + b * (3 * u2 - 2 * u3) + mb * h * (u3 - u2);
    }
  return t[n - 1][1];
}
// ---- heads ----
// One sculpt serves everybody. Its grid lines run where a face has its edges: along the lids, between the lips, under the jaw. People differ in the weights
// put on it (Shape) and in age. th is the way round the head from the nose, y runs from chin to crown; "az" is the distance from the middle of the face,
// measured at the height of the eyes. A template vertex of skin stores
//   c[0] slot     c[1] shade     m[0] below 128 blood, from 128 on the colour of the lips     m[1] beard     m[2] goatee     m[3] cropped hair of the head
//   c[2] jaw: the share (255 all) in which it swings with the jaw, round an axis through HINGE from ear to ear
//   c[3] lid: 128 + the way it moves up when the eye shuts, in tenths of a millimetre of the template; what moves must stay EYE_R + .0014 from EYE to clear the ball.
//        or enum Mouth, on the inner side of the lips
// Eyeballs are the vertices with slot C_WHITE or C_IRIS (left z < 0, right z > 0); they turn round EYE. See Mien for how all of it moves.
enum Mouth { M_DARK, M_GUM, M_TIP, M_THROAT, M_END };  // the edges of the dark behind the lips; upper and lower end of the teeth; where the dark goes on below them
static const float EYE_R = .0220f, EYE_IN = .0165f, EYE_OUT = .0500f, EYE_Y = .004f, MOUTH = .0292f, MOUTH_Y = -.0705f, CHEEK = .0735f;
static const vec3 EYE{.0570f, .0040f, .0320f}, HINGE{.004f, -.012f, 0};
static float skullWidth(float y) {
  static const float W[][2] = {{-.126f, .020f}, {-.118f, .034f}, {-.108f, .0450f}, {-.092f, .0540f}, {-.072f, .0605f}, {-.045f, .0662f}, {-.02f, .0708f},
                               {0, .0735f},     {.03f, .0765f},  {.06f, .0785f},   {.09f, .0690f},  {.105f, .0580f},  {.117f, .0445f}, {.126f, .0310f}, {.131f, .0195f}, {.134f, 0}};
  return curve(W, 16, y);
}
// The bare skull that hair and hats are fitted to. c, s: cosine and sine of the way round.
static vec3 headAt(float c, float s, float y) {
  static const float F[][2] = {{-.126f, .066f}, {-.118f, .079f}, {-.106f, .0845f}, {-.090f, .0835f}, {-.070f, .087f}, {-.046f, .0885f}, {-.02f, .0885f}, {.008f, .0905f},
                               {.026f, .0950f}, {.05f, .0955f},  {.075f, .0885f},  {.095f, .0765f},  {.110f, .0620f}, {.120f, .0480f}, {.127f, .0350f},  {.1315f, .0210f}, {.134f, 0}},
                     B[][2] = {{-.126f, .030f}, {-.10f, .048f}, {-.07f, .066f}, {-.04f, .085f}, {-.01f, .101f}, {.03f, .1115f},
                               {.06f, .1090f},  {.09f, .0940f}, {.108f, .0755f}, {.120f, .0570f}, {.128f, .0400f}, {.132f, .0230f}, {.134f, 0}},
                     P[][2] = {{-.12f, .95f}, {-.07f, 1.0f}, {-.03f, .92f}, {.005f, .86f}, {.05f, .80f}, {.10f, .85f}, {.134f, 1}};
  static const int N = 1024;
  static const auto T = [] {  // the curves looked up beforehand, every quarter of a millimetre
    std::array<std::array<float, 4>, N + 2> t{};
    for (int i = 0; i <= N + 1; i++) {
      const float h = std::min(-.126f + .260f * i / N, .134f);
      t[i] = {curve(F, 17, h), curve(B, 13, h), curve(P, 7, h), skullWidth(h)};
    }
    return t;
  }();
  const float x = clampf((y + .126f) * (N / .260f), 0, N), k = x - (int)x;
  const float *a = T[(int)x].data(), *b = T[(int)x + 1].data();
  return {c > 0 ? powf(c, lerp(a[2], b[2], k)) * lerp(a[0], b[0], k) : c * lerp(a[1], b[1], k), y, s * lerp(a[3], b[3], k)};
}
static vec3 headP(float th, float y) { return headAt(cosf(th), sinf(th), y); }
struct Shape {  // each about -1 .. 1, 0 is the average
  float jawW, jawA, chinW, chinF, chinL, boneW, cheek, noseL, noseW, noseP, hump, tip, ridge, eyeZ, eyeH, tilt, hood, mouthW, lipU, lipL, browT, browA, browY, ear, skew;
};
struct Skin1 {
  vec3 p;
  float shade = 1, lip = 0, blood = 0, beard = 0, goat = 0, crop = 0, jaw = 0, lid = 0;
};
enum Edge { E_NONE, E_LID_LOW, E_LID_LOW_IN, E_LID_UP_IN, E_LID_UP, E_LIP_LOW, E_LIP_LOW_IN, E_LIP_UP_IN, E_LIP_UP };
static float hump(float d, float w) {  // close to exp(-(d / w)^2) and several times faster: a face takes a quarter of a million of them
  float k = 1 - d * d / (16 * w * w);
  if (k < .4f) return 0;
  k *= k, k *= k, k *= k;
  return k * k;
}
static float hairline(float a) {  // height of the edge of the hair, a from the middle of the forehead round to the nape
  static const float H[][2] = {{0, .0850f},   {.25f, .0870f}, {.50f, .0830f}, {.72f, .068f},  {.95f, .050f},  {1.10f, .026f},  {1.205f, -.009f}, {1.28f, -.0165f}, {1.41f, -.0170f},
                               {1.485f, .004f}, {1.58f, .027f}, {1.76f, .024f}, {1.88f, -.008f}, {2.02f, -.044f}, {2.45f, -.062f}, {3.15f, -.068f}};
  return curve(H, 16, a);
}
// Most terms of the sculpt depend on the height alone or on the way round alone. ROW and COL work them out once for every row and column of a grid.
struct Memo {
  uint64_t has[3] = {};
  float v[192];
  template <int K, class F> float at(const F &f) {
    static_assert(K >= 0 && K < 192, "more room needed");
    if (!(has[K >> 6] >> (K & 63) & 1)) has[K >> 6] |= 1ull << (K & 63), v[K] = f();
    return v[K];
  }
};
static constexpr int MEMO = __COUNTER__ + 1;
// a: the way round from the nose. Fills in the point on the right (z > 0) and the one on the left, which differ only in what is uneven about a face.
static void sculpt(const Shape &f, float old, bool fem, float a, float yc, int edge, Memo &col, Memo &row, Skin1 *both) {
  Skin1 half;
#define ROW(x) row.at<__COUNTER__ - MEMO>([&] { return x; })
#define COL(x) col.at<__COUNTER__ - MEMO>([&] { return x; })
  const float az = a < PI / 2 ? CHEEK * COL(sinf(a)) : CHEEK + (a - PI / 2) * .07f, man = fem ? 0 : 1;
  float y = yc;
  // the jaw: lower rows climb towards the ear, the last ones turn in to the neck
  static const float J[][2] = {{0, -.1185f}, {.45f, -.1150f}, {.80f, -.1050f}, {1.10f, -.0930f}, {1.35f, -.0790f}, {1.55f, -.0670f}, {1.80f, -.0640f}, {2.2f, -.080f}, {3.15f, -.095f}};
  const float edge_ = COL(curve(J, 9, a)) + (a > .9f && a < 1.75f ? -.004f * f.jawA * COL(hump(a - 1.38f, .25f)) : 0), t = sat((-.040f - yc) / .078f), under = ROW(smooth(-.1195f, -.126f, yc));
  y += (edge_ + .118f) * powf(t, lerp(1.f, 2.5f, COL(smooth(1.1f, .45f, a))));
  // the eye: lids part along the row EYE_Y
  const float ez = (az - (EYE_IN + EYE_OUT) * .5f) / ((EYE_OUT - EYE_IN) * .5f), in = std::max(0.f, 1 - ez * ez),
              up = (fem ? .0050f : .0044f) * (1 + .20f * f.eyeH - .10f * old) * COL(powf(in, .72f)) * (1 - .14f * ez), lo = .0052f * (1 + .12f * f.eyeH) * COL(powf(in, .85f)) * (1 + .15f * ez);
  if (a < 1.1f && fabsf(yc - EYE_Y) < .05f) {
    const float d = yc - EYE_Y, line = clampf(ez, -1.4f, 1.4f) * (.0008f + .0016f * f.tilt);
    y += line * ROW(hump(d, .022f));
    const bool above = edge == E_LID_UP || edge == E_LID_UP_IN || (!edge && d > 0);
    y += above ? up * ROW(expf(-d / .0125f)) : -lo * ROW(expf(d / .0125f));
    half.lid = above ? -.76f * (up + lo) * ROW(expf(-d / .009f)) : .24f * (up + lo) * ROW(expf(d / .009f));
  }
  // the mouth: lips part along the row MOUTH_Y, their borders close up towards the corners
  const float mz = az / MOUTH, ml = yc - MOUTH_Y;
  const float bow = mz < 1 ? (.84f + .20f * COL(hump(mz - .22f, .17f))) * COL(powf(std::max(0.f, 1 - powf(mz, 2.1f)), .72f)) : 0, full = mz < 1 ? COL(powf(std::max(0.f, 1 - powf(mz, 2.4f)), .62f)) : 0,
              thin = 1 - .22f * old;
  if (a < 1.0f && ml > -.032f && ml < .032f) {
    const float ku = std::max(.20f, bow * (.92f + .30f * f.lipU + (fem ? .06f : -.06f)) * thin), kl = std::max(.20f, full * (.95f + .28f * f.lipL + (fem ? .08f : -.04f)) * thin),
                back = COL(smooth(.98f, 1.42f, mz));
    const float seam = -.0009f * COL(hump(mz, .22f)) + .0006f * COL(hump(mz - .45f, .25f)) - .0010f * COL(smooth(.75f, 1.f, mz)) * COL(smooth(1.6f, 1.f, mz)) * (.6f + old);
    const float k = ml > 0 ? lerp(lerp(ku, 1.f, ROW(smooth(.011f, .021f, ml))), 1.f, back) : lerp(lerp(kl, 1.f, ROW(smooth(-.011f, -.019f, ml))), 1.f, back);
    y += MOUTH_Y + ml * k + seam * ROW(hump(ml, .018f)) - yc;
  }
  // the head without a face
  vec3 q = headAt(COL(cosf(a)), COL(sinf(a)), clampf(y, -.126f, .134f));
  q.x += a < PI / 2 ? -.002f * (1 - man) * hump(y - .026f, .02f) : 0;
  q.z *= 1 + (.115f * f.jawW - (fem ? .085f - .05f * old : 0) + .05f * old * COL(smooth(.9f, .4f, a))) * smooth(-.030f, -.075f, y) + .055f * f.boneW * hump(y + .012f, .03f) * COL(smooth(1.24f, .96f, a));  // no wider under the hair, which is made to fit every face
  q.z *= 1 - .24f * COL(smooth(1.45f, 1.95f, a)) * smooth(-.015f, -.075f, y);  // behind the jaw the head runs into the neck
  q.z += (.0022f * f.jawA * hump(y + .066f, .018f) * COL(hump(a - 1.35f, .4f)) - .0020f * old * hump(y - .040f, .02f) * COL(hump(az - .064f, .012f)));
  if (under > 0) {
    q.x = lerp(q.x, q.x * .42f - .014f * COL(smooth(1.2f, 0, a)), under);
    q.z *= 1 - .42f * under;
    y += under * .010f * COL(smooth(0, .8f, a));
  }
  float dx = 0, dz = 0, dy = 0, shade = 1;
  if (a < 1.45f && yc < .075f) {
    // eye sockets, brow and bone under the eye
    dx -= (.0085f + .0012f * f.ridge * man) * COL(hump(az - .0330f, .0200f)) * ROW(hump(yc - .0060f, .0135f)) + .0105f * COL(hump(az - .0150f, .0085f)) * ROW(hump(yc - .0050f, .0110f));
    dx += (.0010f + man * (.0020f + .0018f * f.ridge)) * ROW(hump(yc - .0240f, .0085f)) * COL(hump(az - .030f, .026f)) + man * .0015f * ROW(hump(yc - .025f, .010f)) * COL(hump(az, .012f));
    dx += (.0030f + .0022f * f.boneW) * ROW(hump(yc + .0170f, .0130f)) * COL(hump(az - .0480f, .0160f)) + (.0040f * f.cheek - .0022f * old + .0017f * (1 - man)) * ROW(hump(yc + .040f, .018f)) * COL(hump(az - .044f, .016f));
    // the mound of the teeth, chin, and the hollow between it and the lip
    dx += .0040f * ROW(hump(yc + .066f, .020f)) * COL(hump(az, .029f)) + (.0040f + .0030f * f.chinF) * ROW(hump(yc + .1080f, .0105f)) * COL(hump(az, .0150f + .004f * f.chinW)) - .0034f * ROW(hump(yc + .0895f, .0060f)) * COL(hump(az, .0200f));
    dz += (.0030f * f.chinW * ROW(hump(yc + .110f, .012f)) + .0048f * f.cheek * ROW(hump(yc + .048f, .026f))) * COL(smooth(.012f, .035f, az));
    dy -= .0080f * f.chinL * ROW(smooth(-.082f, -.112f, yc)) * COL(smooth(1.35f, .6f, a));
    // nose
    const float nw = 1 + .26f * f.noseW + (fem ? -.14f : .05f);
    if (yc > -.0815f && yc < .0375f) {
      static const float N[][2] = {{-.0530f, 0}, {-.0490f, .0015f}, {-.0455f, .0125f}, {-.0425f, .0205f}, {-.0380f, .0238f}, {-.0320f, .0232f}, {-.0240f, .0190f},
                                   {-.0140f, .0138f}, {-.0030f, .0078f}, {.0060f, .0030f}, {.0150f, .0004f}, {.024f, 0}};
      const float rw = (.0070f + .0040f * ROW(smooth(-.012f, -.034f, yc)) - .0062f * ROW(smooth(-.039f, -.0475f, yc)) + .0012f * ROW(hump(yc + .004f, .010f))) * (1 + .18f * f.noseW + (fem ? -.13f : .02f)),
                  ridge = expf(-(az / rw) * (az / rw) * .72f);
      dx += (ROW(curve(N, 12, yc)) * (1 + .24f * f.noseP - (fem ? .16f : 0)) + .0026f * f.hump * ROW(hump(yc + .010f, .011f)) - .0016f * std::max(0.f, -f.hump) * ROW(hump(yc + .012f, .012f))) * ridge;
      dx += .0086f * ROW(hump(yc + .0392f, .0060f)) * COL(hump(az - .0136f * nw, .0054f * nw)) - .0016f * ROW(hump(yc + .0420f, .0080f)) * COL(hump(az - .0222f * nw, .0034f));
      dx -= .0040f * ROW(hump(yc + .0470f, .0024f)) * COL(hump(az - .0075f * nw, .0038f));
      dy += (.0034f * f.tip - .0022f * old) * ROW(hump(yc + .038f, .010f)) * COL(hump(az, .013f)) - (.0050f * f.noseL - (fem ? .0020f : 0)) * ROW(hump(yc + .038f, .014f)) * COL(hump(az, .024f));
      dy += .0016f * ROW(hump(yc + .0452f, .0022f)) * COL(hump(az - .0085f * nw, .0040f));
      dz += (nw - 1) * .0100f * ROW(hump(yc + .041f, .011f)) * COL(hump(az - .015f, .011f));
    }
    // lips, philtrum
    if (ml > -.0315f && ml < .0325f) {
      const float lu = sat(ml / .011f), ll = sat(-ml / .011f), lipz = mz < 1 ? COL(powf(std::max(0.f, 1 - mz * mz), .6f)) : 0;
      dx += ml >= 0 ? .0033f * (1 + .35f * f.lipU) * thin * ROW(sinf(PI * powf(lu, .75f))) * lipz + .0007f * ROW(hump(ml - .0115f, .0022f)) * lipz
                    : .0043f * (1 + .35f * f.lipL) * thin * ROW(sinf(PI * powf(ll, .85f))) * COL(powf(lipz, 1.2f));
      dx -= .0016f * ROW(hump(ml, .0020f)) * COL(smooth(1.10f, .88f, mz)) + .0016f * COL(hump(mz - 1.03f, .20f)) * ROW(hump(ml, .010f));
      dx += (.0007f * COL(hump(az - .0062f, .0026f)) - .0008f * COL(hump(az, .0032f))) * ROW(hump(yc + .0545f, .0052f));
    }
    // the fold from the nose past the mouth, bags, jowls
    {
      const float v = sat((-.038f - yc) / .044f), fz = lerp(.0215f * nw, .0395f, ROW(powf(v, .85f))), on = ROW(smooth(-.032f, -.046f, yc)) * ROW(smooth(-.092f, -.072f, yc));
      const float deep = (.0006f + .0026f * old + .0004f * std::max(0.f, f.cheek)) * on;
      dx += deep * (hump(az - fz - .0085f, .0075f) - .80f * hump(az - fz, .0056f));
      shade *= 1 - (.02f + .07f * old) * on * hump(az - fz, .0060f);
      dx += old * (.0026f * ROW(hump(yc + .0105f, .0055f)) - .0016f * ROW(hump(yc + .0185f, .0040f))) * COL(hump(az - .033f, .015f));
      shade *= 1 - (.07f + .15f * old) * ROW(hump(yc + .0150f, .0055f)) * COL(hump(az - .030f, .015f));
      dz += .0040f * old * ROW(hump(yc + .092f, .014f)) * COL(hump(az - .052f, .012f));
      dy -= .0040f * old * ROW(hump(yc + .100f, .014f)) * COL(hump(az - .048f, .014f));
    }
  }
  for (float s : {1.f, -1.f}) {
    Skin1 r = half;
    vec3 p{q.x, q.y, s * q.z};
    float sh = shade;
    p.x += dx + s * f.skew * .0009f * ROW(hump(yc + .070f, .03f)) * COL(hump(az - .03f, .02f));
    p.z += s * (dz + .0030f * f.eyeZ * ROW(hump(yc - .004f, .020f)) * COL(hump(az - .034f, .022f)));
    p.z = lerp(p.z, p.z * (1 + .085f * f.mouthW), ROW(hump(ml, .020f)) * COL(smooth(1.8f, 1.1f, mz)) * (a < 1));
    p.z += f.skew * .0012f * ROW(hump(yc + .036f, .018f)) * COL(hump(az, .016f));
    p.y = y + dy;
    // lids lie on the ball
    if (a < 1.05f && yc > -.022f && yc < .034f) {
      const float ry = p.y - EYE.y, rz = fabsf(p.z) - EYE.z - .0030f * f.eyeZ, q2 = EYE_R * EYE_R - ry * ry - rz * rz;
      if (q2 > 0) {
        const float ball = EYE.x + sqrtf(q2), k = .0022f, d = ball + .0014f - p.x, lap = clampf(.5f + .5f * d / k, 0, 1);
        p.x = lerp(p.x, ball + .0014f, lap) + k * lap * (1 - lap);
        if (edge == E_LID_LOW_IN || edge == E_LID_UP_IN) p.x = ball - .0006f;
      }
      const float win = COL(smooth(1.35f, .9f, fabsf(ez))), fold = .0118f - .0034f * std::max(0.f, f.hood) - .0020f * old;
      p.x += win * ((.0010f + .0013f * f.hood + .0012f * old) * ROW(hump(yc - fold - .0045f, .0042f)) - .0012f * ROW(hump(yc - fold, .0022f)));
      sh *= 1 - win * .26f * ROW(hump(yc - fold, .0024f));
      if (edge == E_LID_UP) sh *= lerp(1.f, fem ? .22f : .40f, COL(smooth(1.02f, .85f, fabsf(ez))));
      if (edge == E_LID_UP_IN) sh *= fem ? .16f : .26f;
      if (edge == E_LID_LOW) sh *= lerp(1.f, fem ? .62f : .78f, COL(smooth(1.02f, .7f, fabsf(ez))));
      if (edge == E_LID_LOW_IN) sh *= .74f, r.blood = .5f;
      r.blood += .22f * win * ROW(hump(yc - EYE_Y, .010f));
    }
    if (edge >= E_LIP_LOW && mz < 1.001f) {
      const float w = COL(smooth(1.f, .8f, mz));
      if (edge == E_LIP_LOW || edge == E_LIP_UP) sh *= .52f;
      else p.x -= .0075f * w, p.y += edge == E_LIP_UP_IN ? .0012f * w : -.0012f * w, sh *= .16f;
    }
    // what colours it
    const float redge = .0010f;
    if (a < 1.1f) {
      r.lip = mz < 1.04f ? (ml >= 0 ? ROW(smooth(.0128f + redge, .0098f, ml)) : ROW(smooth(-.0128f - redge, -.0095f, ml))) * COL(smooth(1.04f, .93f, mz)) : 0;
      r.blood += .55f * ROW(hump(yc + .036f, .010f)) * COL(hump(az, .014f)) + .40f * ROW(hump(yc + .024f, .015f)) * COL(hump(az - .044f, .016f)) + .18f * ROW(hump(yc + .108f, .010f)) * COL(hump(az, .014f));
      sh *= 1 - .74f * ROW(hump(yc + .0452f, .0021f)) * COL(hump(az - .0078f * (1 + .2f * f.noseW), .0030f));
    }
    const float n = (COL(sinf(a * 23)) * ROW(cosf(yc * 137)) + COL(cosf(a * 23)) * ROW(sinf(yc * 137)) + ROW(sinf(yc * 380)) * (s > 0 ? COL(cosf(a * 11 - 1)) : COL(cosf(a * 11 + 1))) - ROW(cosf(yc * 380)) * (s > 0 ? COL(sinf(a * 11 - 1)) : COL(sinf(a * 11 + 1)))) * .0010f;
    if (yc < .013f) {
      static const float U[][2] = {{0, -.0500f}, {.30f, -.0510f}, {.42f, -.0580f}, {.60f, -.0600f}, {.85f, -.0470f}, {1.10f, -.0260f}, {1.25f, -.004f}, {1.40f, .006f}, {1.52f, -.030f}, {1.75f, -.07f}};
      const float top = COL(curve(U, 10, a)) + n, m = smooth(top + .004f, top - .007f, yc) * COL(smooth(1.75f, 1.45f, a));
      r.beard = m * (1 - r.lip) * (1 - .55f * COL(smooth(.55f, .8f, a)) * COL(smooth(1.2f, .9f, a)) * ROW(smooth(-.075f, -.055f, yc)));
      r.beard *= (1 - .75f * ROW(hump(yc + .0545f, .0060f)) * COL(hump(az, .0030f))) * (1 - .85f * COL(hump(mz - 1.10f, .26f)) * ROW(hump(ml, .0055f)));
      r.goat = r.beard * (yc > -.075f ? smooth(.043f, .028f, az + n) : smooth(.040f, .022f, az + n)) * ROW(smooth(-.128f, -.118f, yc));
    }
    r.crop = smooth(-.004f, .005f, yc - COL(hairline(a)) - n);
    {  // the lips part up to the corner, which goes half the way; beyond it the cheek stretches in one piece
      const bool low = ml < 0 || edge == E_LIP_LOW || edge == E_LIP_LOW_IN;
      const float corner = mz < 1 ? COL(.5f * smooth(.30f, 1.f, mz)) : COL(lerp(.5f, .92f, smooth(1.f, 1.8f, mz)));
      r.jaw = COL(smooth(1.45f, .75f, a)) * (low ? lerp(mz < 1 ? 1 - corner : corner, 1.f, ROW(smooth(0, -.022f, ml))) : corner * ROW(smooth(.042f, 0, ml)));
    }
    r.shade = sh;
    r.p = p;
    *both++ = r;
  }
#undef ROW
#undef COL
}
static Skin1 sculpt(const Shape &f, float old, bool fem, float th, float yc, int edge) {
  Memo col, row;
  Skin1 both[2];
  sculpt(f, old, fem, fabsf(th), yc, edge, col, row, both);
  return both[th < 0];
}
enum { FACES = 16 + FC_END - FC_DEX };
static const Shape SHAPE[FACES] = {
    // jaw: width, angle; chin: width, forward, length; cheekbones, cheeks; nose: length, width, projection, hump, tip up; brow ridge; eyes: spacing, opening, tilt, hood;
    // mouth: width, upper, lower lip; brows: weight, arch, height; ears; how far from even it is
    {.0f, .1f, .1f, .1f, .0f, .0f, .0f, .0f, .0f, .0f, .1f, .0f, .1f, .0f, .0f, .0f, .1f, .0f, .0f, .0f, .1f, .0f, .0f, .0f, .5f},
    {.7f, .9f, .9f, .5f, .1f, .2f, -.2f, .0f, .3f, .1f, .2f, -.2f, .8f, .1f, -.3f, -.2f, .4f, .3f, -.4f, .0f, .6f, -.4f, -.6f, .0f, -.7f},
    {-.6f, .0f, -.2f, .2f, .8f, -.3f, -.7f, .8f, -.4f, .5f, .3f, -.3f, .3f, -.3f, .0f, .1f, .0f, -.2f, -.4f, -.2f, .0f, .3f, .2f, .5f, .8f},
    {.5f, -.5f, .2f, -.3f, -.4f, .1f, 1.f, -.4f, .7f, -.2f, -.3f, .3f, -.4f, .2f, .2f, .0f, .2f, .1f, .5f, .5f, -.1f, .1f, .3f, .2f, -.5f},
    {.1f, .3f, .0f, -.1f, -.1f, .9f, -.1f, -.2f, .3f, -.5f, -.4f, .1f, -.4f, .4f, -.2f, .7f, .9f, .0f, .1f, .2f, -.2f, -.1f, .3f, -.2f, .4f},
    {-.1f, .3f, .2f, -.1f, .2f, .1f, -.3f, .5f, .1f, .9f, 1.f, -.6f, .5f, -.2f, .0f, -.2f, .3f, .1f, -.2f, .1f, .9f, .0f, -.2f, .3f, .9f},
    {.4f, .5f, .4f, .3f, .1f, .4f, .1f, .0f, .9f, .0f, -.1f, .0f, .3f, .3f, .1f, .1f, .0f, .5f, .8f, .8f, .2f, -.2f, -.1f, -.1f, -.4f},
    {-.7f, -.4f, -.6f, -.7f, -.3f, -.2f, .1f, .2f, -.1f, .3f, .2f, .5f, -.2f, -.1f, .5f, -.2f, -.3f, -.3f, .1f, -.2f, -.3f, .4f, .4f, .9f, .6f},
    {.0f, .0f, .0f, .0f, .0f, .1f, .1f, .0f, .0f, .0f, .0f, .1f, .0f, .0f, .1f, .1f, .0f, .0f, .1f, .1f, .0f, .1f, .0f, .0f, .5f},
    {.8f, .7f, .6f, .4f, .1f, .2f, -.2f, .1f, .1f, .2f, .1f, -.1f, .0f, .1f, -.1f, .0f, .2f, .3f, -.1f, .1f, .5f, -.3f, -.3f, .1f, -.6f},
    {-.4f, .0f, -.6f, .0f, -.2f, .8f, .1f, -.3f, -.4f, -.1f, -.2f, .5f, .0f, .2f, .5f, .5f, -.1f, -.1f, .3f, .4f, -.1f, .6f, .3f, -.2f, .4f},
    {.6f, -.4f, .1f, -.2f, -.3f, .0f, 1.f, -.4f, .3f, -.3f, -.3f, .4f, .0f, .1f, .3f, .0f, .1f, .0f, .4f, .3f, .0f, .0f, .2f, .1f, -.4f},
    {-.1f, .1f, .1f, .2f, .4f, .0f, -.2f, .5f, .0f, .5f, .6f, -.3f, .3f, -.2f, .0f, -.1f, .2f, .2f, -.2f, .0f, .4f, .4f, .0f, .3f, .8f},
    {.2f, .1f, .1f, .2f, .0f, .4f, .2f, -.1f, .9f, -.1f, -.2f, .0f, .0f, .3f, .3f, .2f, .0f, .5f, .9f, .9f, .1f, .2f, .1f, -.1f, -.3f},
    {.1f, .2f, -.2f, -.2f, -.2f, .9f, .3f, -.3f, .2f, -.6f, -.5f, .1f, .0f, .4f, -.1f, .8f, 1.f, -.1f, .1f, .2f, -.2f, .0f, .3f, -.2f, .5f},
    {-.2f, .3f, -.1f, .3f, .1f, .5f, -.4f, .3f, -.3f, .3f, .1f, .0f, .1f, -.1f, .0f, .2f, .1f, .1f, -.4f, -.2f, .1f, .5f, .1f, .1f, -.7f},
    {-.1f, .5f, .2f, .3f, .1f, .4f, -.4f, .1f, .1f, .2f, .3f, .0f, .3f, .0f, .1f, .1f, .1f, .2f, .1f, .2f, .5f, .1f, -.1f, .3f, .7f},     // Dex
    {-.2f, .1f, -.3f, .1f, -.2f, .6f, .3f, -.2f, .2f, -.1f, -.1f, .3f, .0f, .2f, .5f, .3f, .0f, .2f, .5f, .6f, .3f, .3f, .1f, .0f, .5f},    // Mina
    {.3f, -.3f, .1f, -.2f, .1f, .0f, .6f, .6f, .7f, .7f, .5f, -.6f, .3f, -.2f, .1f, -.7f, .4f, .2f, -.5f, .1f, .8f, .2f, .1f, .9f, -.8f},    // Murray
    {.4f, .5f, .3f, .3f, .2f, .5f, -.1f, .2f, .0f, .4f, .4f, .0f, .0f, .0f, .1f, .2f, .3f, .4f, .2f, .3f, -.2f, .8f, .4f, .0f, .5f},       // Lorraine
    {-.2f, .2f, .0f, .1f, .2f, .5f, -.4f, -.1f, .6f, .0f, -.1f, .1f, .0f, .2f, .3f, .1f, -.1f, .4f, .6f, .7f, .0f, .2f, .1f, .1f, .5f},     // Mo
    {-.4f, .1f, -.1f, .3f, .5f, .1f, -.7f, .8f, .0f, .9f, .8f, -.4f, .5f, -.4f, .2f, -.3f, .2f, .0f, -.3f, .0f, 1.f, .6f, .1f, .7f, .8f},    // Vic Lazlo
    {.7f, .1f, .4f, -.2f, -.1f, .1f, .9f, -.2f, .3f, .0f, -.2f, .5f, .0f, .1f, .3f, -.2f, .0f, .1f, .0f, .3f, .0f, .1f, .2f, .5f, -.6f},     // Chip
    {.9f, -.2f, .5f, -.1f, .2f, .0f, .8f, .1f, .2f, .3f, .1f, .1f, .4f, -.3f, -.4f, -.1f, .7f, -.4f, -.5f, .1f, .2f, .5f, .1f, .0f, .6f},     // Preston Lott
    {-.1f, .0f, .0f, .0f, .0f, .3f, .4f, .0f, .1f, .1f, .1f, .2f, .0f, .1f, .3f, -.1f, .2f, .0f, -.1f, .1f, -.3f, .3f, .2f, .3f, .5f},      // Bea
    {.3f, .2f, .1f, .1f, .0f, .5f, .5f, .0f, .5f, .0f, .0f, .1f, .0f, .2f, .2f, .1f, .2f, .3f, .4f, .5f, -.2f, .2f, .1f, .2f, -.5f},        // Dot
    {-.3f, .2f, -.2f, .1f, .2f, .4f, -.4f, .4f, -.2f, .5f, .5f, -.1f, .0f, -.2f, .2f, .2f, .1f, -.2f, -.3f, .0f, -.2f, .7f, .3f, .4f, .7f},   // Fay
    {.0f, .4f, .0f, .3f, .1f, .5f, -.4f, .2f, .1f, .4f, .4f, .0f, .1f, .1f, .1f, .3f, .1f, .2f, .2f, .4f, .4f, .4f, .0f, .0f, -.5f},        // Ruth Vega
    {.6f, .3f, .5f, .2f, .0f, .1f, .4f, .4f, .9f, .5f, .3f, -.3f, .6f, .1f, -.1f, -.4f, .5f, .3f, -.3f, .1f, .9f, -.1f, -.3f, .6f, .6f},     // Gus
};
static Vtx skinVtx(const Skin1 &k) {  // uv.x is the caller's
  Vtx v{};
  v.p = k.p;
  v.uv = {0, k.p.y};
  v.c[0] = C_SKIN;
  v.c[1] = MB::b8(k.shade * (180 / 255.f));
  v.c[2] = MB::b8(k.jaw);
  v.c[3] = (uint8_t)clampf(128 + k.lid * 1e4f, M_END, 255);
  v.m[0] = k.lip > .01f ? 128 + (int)(127 * sat(k.lip)) : (int)(127 * sat(k.blood));
  v.m[1] = MB::b8(k.beard);
  v.m[2] = MB::b8(k.goat);
  v.m[3] = MB::b8(k.crop);
  return v;
}
static void headGrid(Mesh &o, const Shape &f, float old, bool fem, int q) {
  static const float C2[] = {0, .0042f, .0082f, .0122f, .0165f, .0205f, .0245f, .0292f, .034f, .0385f, .0425f, .0465f, .0500f, .0545f, .0590f, .0635f, .0680f},
                     C1[] = {0, .0052f, .0112f, .0165f, .0225f, .0292f, .034f, .0395f, .0450f, .0500f, .0560f, .0630f}, C0[] = {0, .0165f, .034f, .0520f};
  static const float A2[] = {1.32f, 1.46f, 1.60f, 1.80f, 2.05f, 2.40f, 2.78f, PI}, A1[] = {1.22f, 1.46f, 1.66f, 1.95f, 2.35f, 2.75f, PI}, A0[] = {1.25f, 1.70f, 2.30f, PI};
  struct Row {
    float y;
    int e;
  };
  static const Row R2[] = {{-.1350f, 0}, {-.1260f, 0}, {-.1200f, 0}, {-.1170f, 0}, {-.1120f, 0}, {-.1050f, 0}, {-.0975f, 0}, {-.0905f, 0}, {-.0855f, 0}, {-.0815f, 0}, {-.0780f, 0}, {-.0740f, 0},
                           {MOUTH_Y, E_LIP_LOW}, {MOUTH_Y, E_LIP_LOW_IN}, {MOUTH_Y, E_LIP_UP_IN}, {MOUTH_Y, E_LIP_UP},
                           {-.0668f, 0}, {-.0630f, 0}, {-.0595f, 0}, {-.0565f, 0}, {-.0520f, 0}, {-.0488f, 0}, {-.0462f, 0}, {-.0438f, 0}, {-.0405f, 0}, {-.0365f, 0}, {-.0315f, 0}, {-.0255f, 0},
                           {-.0190f, 0}, {-.0130f, 0}, {-.0075f, 0}, {-.0028f, 0}, {.0014f, 0}, {EYE_Y, E_LID_LOW}, {EYE_Y, E_LID_LOW_IN}, {EYE_Y, E_LID_UP_IN}, {EYE_Y, E_LID_UP},
                           {.0053f, 0}, {.0088f, 0}, {.0116f, 0}, {.0142f, 0}, {.0185f, 0}, {.0240f, 0}, {.0300f, 0}, {.0380f, 0}, {.0480f, 0}, {.0600f, 0}, {.0730f, 0}, {.0860f, 0}, {.0940f, 0},
                           {.1050f, 0}, {.1160f, 0}, {.1250f, 0}, {.1310f, 0}, {.1339f, 0}},
                   R1[] = {{-.1260f, 0}, {-.1195f, 0}, {-.1150f, 0}, {-.1060f, 0}, {-.0960f, 0}, {-.0885f, 0}, {-.0815f, 0}, {-.0760f, 0},
                           {MOUTH_Y, E_LIP_LOW}, {MOUTH_Y, E_LIP_LOW_IN}, {MOUTH_Y, E_LIP_UP_IN}, {MOUTH_Y, E_LIP_UP},
                           {-.0650f, 0}, {-.0595f, 0}, {-.0545f, 0}, {-.0485f, 0}, {-.0450f, 0}, {-.0405f, 0}, {-.0345f, 0}, {-.0250f, 0}, {-.0140f, 0}, {-.0050f, 0},
                           {.0014f, 0}, {EYE_Y, E_LID_LOW}, {EYE_Y, E_LID_LOW_IN}, {EYE_Y, E_LID_UP_IN}, {EYE_Y, E_LID_UP},
                           {.0054f, 0}, {.0112f, 0}, {.0155f, 0}, {.0240f, 0}, {.0340f, 0}, {.0500f, 0}, {.0680f, 0}, {.0790f, 0}, {.0880f, 0}, {.1060f, 0}, {.1230f, 0}, {.1310f, 0}, {.1339f, 0}},
                   R0[] = {{-.1240f, 0}, {-.1150f, 0}, {-.0920f, 0}, {-.0700f, 0}, {-.0500f, 0}, {-.0370f, 0}, {-.0130f, 0}, {EYE_Y, 0}, {.0230f, 0}, {.0500f, 0}, {.0880f, 0}, {.1160f, 0}, {.1339f, 0}};
  static const struct {
    const float *c, *a;
    const Row *r;
    int nc, na, nr;
  } G[] = {{C0, A0, R0, 4, 4, 13}, {C1, A1, R1, 12, 7, 40}, {C2, A2, R2, 17, 8, 55}};
  const auto &g = G[q];
  const int half = g.nc + g.na - 1, w = 2 * half + 1;
  float th[64], az[64];
  for (int i = 0; i <= half; i++) {
    th[half + i] = i < g.nc ? asinf(g.c[i] / CHEEK) : g.a[i - g.nc];
    th[half - i] = -th[half + i];
    az[half + i] = az[half - i] = i < g.nc ? g.c[i] : 1;
  }
  const uint32_t b = (uint32_t)o.v.size();
  Memo col[32];
  Skin1 sides[32][2];
  for (int j = 0; j < g.nr; j++) {
    Memo row;
    for (int i = 0; i <= half; i++) sculpt(f, old, fem, th[half + i], g.r[j].y, g.r[j].e, col[i], row, sides[i]);
    for (int i = 0; i < w; i++) {
      Skin1 &k = i < half ? sides[half - i][1] : sides[i - half][0];
      if (!q) {  // too small for eyes: they are painted
        if (g.r[j].y == EYE_Y && az[i] == .034f) k.shade *= .72f;
        if (g.r[j].y == EYE_Y && az[i] == .0165f) k.shade *= .74f;
        if (j == 3 && az[i] < .02f) k.shade *= .92f, k.lip *= fem ? .50f : .22f;  // a row here is as wide as the whole mouth: the patch between the lips says the rest
      }
      o.v.push_back(skinVtx(k));
      o.v.back().uv.x = th[i] * .085f;
      if (g.r[j].e == E_LIP_UP_IN || g.r[j].e == E_LIP_LOW_IN) o.v.back().c[3] = M_DARK;
    }
  }
  auto P = [&](int i, int j) { return o.v[b + j * w + i].p; };
  float dark[55 * 64];
  const float reach[] = {q ? .0012f : .006f, q ? .006f : .010f, .014f};  // for the normals, and for how hollow the place is
  float across[55 * 64], along[55 * 64];  // the lengths of the edges to the next column and row
  for (int j = 0; j < g.nr; j++)
    for (int i = 0; i < w; i++) across[j * w + i] = i + 1 < w ? len(P(i + 1, j) - P(i, j)) : 0, along[j * w + i] = j + 1 < g.nr ? len(P(i, j + 1) - P(i, j)) : 0;
  for (int j = 0; j < g.nr; j++)
    for (int i = 0; i < w; i++) {
      if (g.r[j].y > .1335f) {  // the crown, where all columns meet
        o.v[b + j * w + i].n = {0, 1, 0};
        dark[j * w + i] = dark[(j - 1) * w + i];
        continue;
      }
      const vec3 p = P(i, j);
      auto walk = [&](int di, int dj, vec3 *to) {  // the points of the surface so far along the grid
        vec3 was = p;
        int x = i, y = j, k = 0;
        for (float gone = 0; k < 3;) {
          int nx = x + di, ny = y + dj;
          if (ny < 0 || ny >= g.nr) break;
          const float d = dj ? along[(dj > 0 ? y : ny) * w + x] : across[y * w + (di > 0 ? x < w - 1 ? x : 0 : x ? nx : w - 2)];
          if (nx < 0) nx = w - 2;
          if (nx >= w) nx = 1;
          const vec3 at = P(nx, ny);
          for (; k < 3 && gone + d >= reach[k]; k++) to[k] = lerp(was, at, (reach[k] - gone) / d);
          gone += d;
          was = at;
          x = nx;
          y = ny;
        }
        for (; k < 3; k++) to[k] = was;
      };
      vec3 up[3], down[3], fore[3], aft[3];
      walk(0, 1, up);
      walk(0, -1, down);
      walk(1, 0, fore);
      walk(-1, 0, aft);
      const int e = q ? 0 : 1;
      vec3 n = cross(up[e] - down[e], fore[e] - aft[e]);
      n = len(n) > 1e-12f ? norm(n) : norm(p);
      o.v[b + j * w + i].n = n;
      float sum = 0;
      for (int k : {q ? 1 : 0, 2}) sum += dot((up[k] + down[k] + fore[k] + aft[k]) * .25f - p, n) / reach[k];
      dark[j * w + i] = clampf(1 - .80f * sum, .58f, 1.08f) * (1 - .14f * sat(-n.y));
    }
  for (int k = 0; k < g.nr * w; k++) {
    uint8_t &c = o.v[b + k].c[1];
    c = (uint8_t)clampf(c * dark[k], 1, 255);
  }
  for (int j = 0; j + 1 < g.nr; j++)
    for (int i = 0; i + 1 < w; i++) {
      const int e0 = g.r[j].e, e1 = g.r[j + 1].e;
      const float z0 = std::min(az[i], az[i + 1]), z1 = std::max(az[i], az[i + 1]);
      if (e0 && e1) {
        if (e0 == E_LID_LOW_IN || (q && e0 == E_LIP_LOW_IN)) continue;
        if (e0 < E_LIP_LOW ? z0 < EYE_IN - 1e-5f || z1 > EYE_OUT + 1e-5f : z1 > MOUTH + 1e-5f) continue;
      }
      const uint32_t k = b + j * w + i;
      for (uint32_t x : {k, k + w, k + w + 1, k, k + w + 1, k + 1}) o.i.push_back(x);
    }
  if (!q) return;
  // Behind the lips: the upper teeth, and the dark below them. As long as the mouth is shut the teeth have no height, and the dark goes all the way.
  int low = 0, first = 0;
  while (g.r[low].e != E_LIP_LOW_IN) low++;
  while (az[first] > MOUTH + 1e-5f) first++;
  const int n = w - 2 * first;  // columns
  const uint32_t t = (uint32_t)o.v.size(), lo = b + low * w + first, hi = lo + w;
  for (int row : {(int)M_GUM, (int)M_TIP, (int)M_THROAT})
    for (int i = 0; i < n; i++) {
      Vtx v = o.v[hi + i];
      v.c[3] = (uint8_t)row;
      if (row != M_THROAT) v.c[1] = MB::b8((row == M_GUM ? .62f : 1) * ((i ^ n / 2) & 1 ? 1 : .80f) * (180 / 255.f));  // every other column runs between two teeth
      o.v.push_back(v);
    }
  for (int i = 0; i + 1 < n; i++)
    for (uint32_t x : {t + n + i, t + i, t + i + 1, t + n + i, t + i + 1, t + n + i + 1, lo + i, t + 2 * n + i, t + 2 * n + i + 1, lo + i, t + 2 * n + i + 1, lo + i + 1}) o.i.push_back(x);
}
static void eyes(Mesh &o, const Shape &f, int q) {
  const int seg = q == 2 ? 20 : 12;
  static const float R2[] = {.0024f, .0030f, .0054f, .0065f, .0074f, .0112f, .0190f}, S2[] = {.05f, .80f, 1.10f, .42f, .94f, .96f, .66f},
                     R1[] = {.0025f, .0032f, .0061f, .0071f, .0190f}, S1[] = {.05f, .92f, .60f, .94f, .72f};
  const float *R = q == 2 ? R2 : R1, *S_ = q == 2 ? S2 : S1;
  const int nr = q == 2 ? 7 : 5, iris = q == 2 ? 4 : 3;
  for (float s : {-1.f, 1.f}) {
    const vec3 c{EYE.x, EYE.y, s * (EYE.z + .0030f * f.eyeZ)}, fw = norm(vec3{1, .010f, s * .085f}), rt = norm(cross(fw, vec3{0, 1, 0})), up = cross(rt, fw);
    const uint32_t b = (uint32_t)o.v.size();
    auto put = [&](float r, float a, int slot_, float shade) {
      const vec3 d = rt * (cosf(a) * r) + up * (sinf(a) * r), n = norm(fw * sqrtf(EYE_R * EYE_R - r * r) + d);
      Vtx v{};
      v.p = c + n * (EYE_R + (slot_ == C_IRIS ? .0003f : 0));
      v.n = n;
      v.uv = {.37f, .21f};
      v.c[0] = (uint8_t)slot_;
      const float y = v.p.y - EYE.y;
      v.c[1] = MB::b8(shade * (1 - .52f * smooth(.0010f, .0062f, y) - .12f * smooth(-.003f, -.006f, y)) * (180 / 255.f));
      v.c[3] = 128;
      o.v.push_back(v);
    };
    put(0, 0, C_IRIS, .05f);
    for (int j = 0; j < nr; j++)
      for (int i = 0; i < seg; i++) put(R[j], TAU * i / seg, j < iris ? C_IRIS : C_WHITE, S_[j]);
    {  // the sky in it: a speck on the same side of both
      const uint32_t c0 = (uint32_t)o.v.size();
      for (int i = 0; i < 6; i++) {
        put(.0029f, .95f, C_LACE, 1);
        o.v.back().p += vec3{.0004f, sinf(TAU * i / 6) * .00085f, cosf(TAU * i / 6) * .00085f};
        o.v.back().c[1] = 180;
      }
      for (uint32_t i = 1; i < 5; i++)
        for (uint32_t x : {c0, c0 + i, c0 + i + 1}) o.i.push_back(x);
    }
    for (int i = 0; i < seg; i++) {
      const uint32_t k = b + 1 + i, k1 = b + 1 + (i + 1) % seg;
      for (uint32_t x : {b, k, k1}) o.i.push_back(x);
      for (int j = 0; j + 1 < nr; j++)
        for (uint32_t x : {k + j * seg, k + (j + 1) * seg, k1 + (j + 1) * seg, k + j * seg, k1 + (j + 1) * seg, k1 + j * seg}) o.i.push_back(x);
    }
  }
}
static void brows(Mesh &o, const Shape &f, float old, bool fem, int q) {
  const int n = q == 2 ? 12 : 6, m = 5;
  for (float s : {-1.f, 1.f}) {
    const uint32_t b = (uint32_t)o.v.size();
    Memo col;
    for (int i = 0; i <= n; i++, col = Memo())
      for (int j = 0; j < m; j++) {
        Memo row;
        static const float V[] = {-1.45f, -.75f, 0, .75f, 1.45f}, G[] = {0, .9f, 1, .9f, 0};
        const float t = (float)i / n, az = lerp(.0105f, .0535f, t), wob = .0005f * sinf(t * 19 + s) * (q == 2),
                    y = .0225f + .0022f * f.browY + (.0040f + .0022f * f.browA + (fem ? .0022f : 0)) * sinf(PI * powf(t, 1.35f)) - .0030f * t * t + (fem ? .0010f : -.0006f),
                    w = (fem ? .0023f : .0036f) * (1 + .35f * f.browT) * (1 + .2f * old * !fem) * (t < .55f ? lerp(.72f, 1.f, t / .55f) : lerp(1.f, .22f, powf((t - .55f) / .45f, 1.2f)));
        Skin1 both[2];
        sculpt(f, old, fem, asinf(az / CHEEK), y + V[j] * w + wob, E_NONE, col, row, both);
        Skin1 &k = both[s < 0];
        const vec3 e = norm(vec3{1, .1f, k.p.z * 9});
        const float g = G[j] * smooth(-.02f, .24f, t) * smooth(1.02f, .72f, t);
        k.p += e * lerp(-.0016f, .0010f, g);
        Vtx v = skinVtx(k);
        v.n = norm(e + vec3{0, V[j] * .06f, 0});
        v.uv = {k.p.y * 1.1f + az * lerp(-.9f, .25f, smooth(0, .4f, t)), az * .30f};
        v.c[0] = C_BROW;
        v.c[1] = 158;
        v.m[1] = MB::b8(g);
        o.v.push_back(v);
      }
    for (int i = 0; i < n; i++)
      for (int j = 0; j + 1 < m; j++) {
        const uint32_t k = b + i * m + j;
        for (uint32_t x : {k, k + 1, k + m + 1, k, k + m + 1, k + m}) o.i.push_back(x);
      }
  }
}
static void ears(Mesh &o, const Shape &f, float old, bool fem, int q) {
  const int seg = q == 2 ? 20 : q ? 12 : 6;
  static const float R2[] = {.0f, .34f, .52f, .66f, .78f, .88f, .97f, 1.f, .86f}, H2[] = {-.0075f, -.0060f, .0014f, .0018f, -.0016f, .0016f, .0022f, -.0018f, -.018f}, S2[] = {.42f, .60f, .95f, 1.02f, .72f, 1.f, 1.02f, .92f, .60f},
                     R1[] = {.0f, .42f, .62f, .80f, .98f, .84f}, H1[] = {-.0075f, -.0050f, .0018f, -.0010f, .0014f, -.016f}, S1[] = {.42f, .64f, 1.f, .80f, 1.f, .55f}, R0[] = {.0f, .95f, .80f}, H0[] = {-.002f, .0012f, -.016f}, S0[] = {.70f, .96f, .6f};
  const float *R = q == 2 ? R2 : q ? R1 : R0, *H = q == 2 ? H2 : q ? H1 : H0, *Sh = q == 2 ? S2 : q ? S1 : S0;
  const int nr = q == 2 ? 9 : q ? 6 : 3;
  const float size = (1 + .12f * f.ear + .10f * old) * (fem ? .92f : 1);
  const vec3 root = sculpt(f, old, fem, 1.60f, -.008f, 0).p;
  for (float s : {-1.f, 1.f}) {
    const uint32_t b = (uint32_t)o.v.size();
    const vec3 out = norm(vec3{-.30f, 0, 1}), back = norm(vec3{-1, 0, -.12f + .0f});
    for (int j = 0; j < nr; j++)
      for (int i = 0; i < seg; i++) {
        const float a = TAU * i / seg;  // from the top backwards
        float u = sinf(a) * .0165f, v = cosf(a) * .0305f;
        u *= v < 0 ? 1 - .16f * (-v / .0305f) : 1 + .06f * v / .0305f;
        const float bk = u / .0165f, lobe = smooth(-.016f, -.026f, v), rim = smooth(-.75f, -.1f, bk) * (1 - lobe), shut = lobe * (j == nr - 1);
        float h = H[j];
        if (j > 1 && j < nr - 1) h = lerp(j < nr - 2 ? -.0010f : 0.f, h, rim);
        h += j < nr - 1 ? .0065f + .0060f * bk * R[j] * (1 + .5f * f.ear) : 0;
        h = lerp(h * (1 - .45f * lobe * (j < nr - 1)), -.0035f, shut);
        const float front = smooth(-.15f, -.70f, bk) * (1 - .15f * lobe);  // in front the ear runs into the cheek
        h -= .0052f * smooth(-.019f, -.0300f, v) * (j < nr - 1);
        if (j > 1) h = lerp(h, j < 3 ? .0022f : lerp(-.0045f, -.0015f, lobe), front);
        u = u * R[j] - .0040f * sat(1 - 1.6f * R[j]);
        v *= R[j];
        u += v * .15f;  // leans back
        vec3 p = back * (u * size) + vec3{0, v * size, 0} + out * h;
        Vtx x{};
        x.p = {root.x - .004f + p.x, root.y + p.y - .001f, s * (root.z - .0010f + p.z)};
        x.uv = {u + .3f, v};
        x.c[0] = C_SKIN;
        x.c[1] = MB::b8(lerp(Sh[j], 1.f, std::max(j > 1 ? front : 0.f, lobe > .5f && j > 1 && j < nr - 1 ? .8f : 0.f)) * (180 / 255.f));
        x.c[3] = 128;
        x.m[0] = 45;
        o.v.push_back(x);
      }
    for (int j = 0; j < nr; j++)
      for (int i = 0; i < seg; i++) {
        auto P = [&](int jj, int ii) { return o.v[b + clampf(jj, 0, nr - 1) * seg + (ii + seg) % seg].p; };
        vec3 n = cross(P(j, i + 1) - P(j, i - 1), P(j + 1, i) - P(j - 1, i)) * -s;
        if (!j) n = {-.3f, 0, s};
        o.v[b + j * seg + i].n = norm(n);
      }
    for (int j = 0; j + 1 < nr; j++)
      for (int i = 0; i < seg; i++) {
        const uint32_t k = b + j * seg + i, k1 = b + j * seg + (i + 1) % seg;
        if (j)
          for (uint32_t x : {k, k + seg, k1 + seg, k, k1 + seg, k1}) o.i.push_back(x);
        else
          for (uint32_t x : {k, k + seg, k1 + seg}) o.i.push_back(x);
      }
  }
}
// Three ages of every face, made when first seen. The finest ones are big (about 200 kB), so only the last few are kept.
static Mesh HEAD[3][FACES][3];
static int ageOf(float age) { return age < .42f ? 0 : age < .76f ? 1 : 2; }
static const Mesh &headMesh(int q, int face, bool fem, float age) {
  static std::mutex made_;
  const std::lock_guard<std::mutex> one(made_);
  static uint32_t used[FACES][3], frame_[FACES][3], calls;
  auto &M = HEAD;
  const int a = ageOf(age);
  Mesh &o = M[q][face][a];
  if (q == 2) used[face][a] = ++calls, frame_[face][a] = gClose.now;
  if (!o.v.empty()) return o;
  if (q == 2) {
    gClose.made = gClose.now;
    for (int n = CloseUps::KEPT; n >= CloseUps::KEPT;) {  // whoever is on the screen now or was a frame ago keeps his, even if that makes one more for a while
      int at = -1;
      n = 0;
      for (int k = 0; k < FACES * 3; k++)
        if (!M[2][k / 3][k % 3].v.empty()) {
          n++;
          if (gClose.now && frame_[k / 3][k % 3] + 1 >= gClose.now) continue;
          if (at < 0 || used[k / 3][k % 3] < used[at / 3][at % 3]) at = k;
        }
      if (n < CloseUps::KEPT || at < 0) break;
      Mesh &old_ = M[2][at / 3][at % 3];
      if (o.v.capacity()) old_ = Mesh();
      else std::swap(o, old_), o.v.clear(), o.i.clear();
    }
  }
  const Shape &f = SHAPE[face];
  const float old = a * .5f;
  if (q == 2) o.v.reserve(3600), o.i.reserve(17000);
  headGrid(o, f, old, fem, q);
  ears(o, f, old, fem, q);
  if (!q) {  // a patch each for white, iris, upper lid and brow, and one for the lips, laid on the coarse skin
    const auto patch = [&](float z0, float z1, float y0, float y1, float dip, int slot_, float shade, float off, float hair = 0) {
      const uint32_t b = (uint32_t)o.v.size();
      const auto skin = [&](float z, float y) {  // on the triangles of headGrid between its columns, whose rows lie at -.013, .004 and .023 there
        const float c[] = {.0165f, .034f, .0520f}, s = fabsf(z);
        const int i = s > .034f;
        const auto at = [&](float yy) { return lerp(sculpt(f, old, fem, asinf(c[i] / CHEEK), yy, 0).p.x, sculpt(f, old, fem, asinf(c[i + 1] / CHEEK), yy, 0).p.x, (s - c[i]) / (c[i + 1] - c[i])); };
        return y < -.05f ? sculpt(f, old, fem, asinf(s / CHEEK), y, 0).p.x : y > EYE_Y ? lerp(at(EYE_Y), at(.023f), (y - EYE_Y) / (.023f - EYE_Y)) : lerp(at(-.013f), at(EYE_Y), (y + .013f) / (EYE_Y + .013f));
      };
      for (float z : {z0, (z0 + z1) * .5f, z1})
        for (float y : {y0, y1}) {
          Skin1 k;
          const float yy = z == z0 || z == z1 ? lerp(y, (y0 + y1) * .5f, dip) : y;
          k.p = {skin(z, yy) + off, yy, z};
          k.shade = shade;
          Vtx v = skinVtx(k);
          v.n = norm(vec3{1, .1f, k.p.z * 9});
          v.c[0] = (uint8_t)slot_;
          v.m[0] = 0;
          v.m[1] = MB::b8(hair);
          o.v.push_back(v);
        }
      for (uint32_t x : {0, 1, 3, 0, 3, 2, 2, 3, 5, 2, 5, 4}) o.i.push_back(b + x);
    };
    for (float s : {-1.f, 1.f}) {
      const float e = s * (EYE.z + .0010f + .0030f * f.eyeZ);
      patch(e - s * .0150f, e + s * .0150f, -.0010f, .0080f, .8f, C_WHITE, .80f, .0032f);
      patch(e - .0058f, e + .0058f, -.0008f, .0078f, .2f, C_IRIS, .42f, .0044f);
      patch(e - s * .0160f, e + s * .0165f, .0066f, .0098f, .5f, C_SKIN, fem ? .20f : .34f, .0050f);
      patch(e - s * .0190f, e + s * .0200f, .0195f + .0022f * f.browY, (fem ? .0238f : .0262f) + .0022f * f.browY, .55f, C_BROW, .88f, .0036f, .85f);
    }
    patch(-.0235f, .0235f, MOUTH_Y - .0036f, MOUTH_Y + .0032f, .7f, C_LIP, fem ? .62f : .52f, .0030f);
  } else {
    eyes(o, f, q);
    brows(o, f, old, fem, q);
  }
  return o;
}
struct Growth {
  float beard, goat, crop;  // how much of each of a template's kinds of hair is there
  vec3 col, brow;
  float cover, thick;
};
// An expression worked out for stamping. It moves the vertices of a template on their way into the world, never the template itself.
struct Mien {
  float up, low, brow, knit, jaw, lips, smile, eyeZ;  // up, low: how far each lid is on its way
  vec3 axis{0, 0, 1};                                 // the eyes turn round it
  float turn, ts, tc, open, bite;                     // open: how far the dark behind the lips has turned into the inside of a mouth, bite: how much of the teeth shows
  Mien(const Expr &e, float eyeZ_) : brow(e.brow), knit(e.knit), jaw(e.jaw), lips(e.lips), smile(e.smile), eyeZ(EYE.z + .0030f * eyeZ_) {
    // the lids go with the eye when it looks up or down, and a narrowed eye is shut mostly from below
    const float d = std::max(0.f, -e.pitch), u = std::max(0.f, e.pitch), n = std::max(0.f, e.lids), w = std::max(0.f, -e.lids);
    up = clampf(lerp(std::min(2.7f * d - 1.4f * u + .24f * n - .26f * w, .92f), 1.05f, e.blink), -.45f, 1.05f);  // shut, it laps over the lower one
    low = clampf(lerp(std::max(-5.0f * d + 1.1f * u + .95f * n - .30f * w, -1.7f), 1.f, e.blink), -1.7f, 1);
    turn = sqrtf(e.yaw * e.yaw + e.pitch * e.pitch);
    if (turn > 1e-4f) axis = vec3{0, -e.yaw, e.pitch} / turn;
    ts = sinf(turn), tc = cosf(turn);
    open = smooth(.06f, .34f, jaw), bite = .0056f * smooth(.10f, .62f, jaw);
  }
  static float shadow(float y) { return 1 - .52f * smooth(.0010f, .0062f, y) - .12f * smooth(-.003f, -.006f, y); }  // of the lids on the ball, see eyes()
  static vec3 round(vec3 v, vec3 k, float s, float c) { return v * c + cross(k, v) * s + k * (dot(k, v) * (1 - c)); }
  void ball(const Vtx &q, vec3 &p, vec3 &n, float &s) const {  // the iris turns as it is, the white is dragged along less and less towards its edge under the lids
    const vec3 c{EYE.x, EYE.y, q.p.z < 0 ? -eyeZ : eyeZ};
    if (q.c[0] == C_LACE && up > .3f) p = lerp(p, c, .12f * smooth(.3f, .7f, up));  // not through the lid
    if (turn <= 1e-4f && up <= 0) return;
    float w = 1;
    if (q.c[0] != C_IRIS) w = q.c[0] == C_LACE ? .5f : sat((dot(q.n, vec3{.9963f, .0100f, q.p.z < 0 ? -.0847f : .0847f}) - .51f) / .42f);  // C_LACE: the sky mirrored in it
    if (w > 0 && turn > 1e-4f) {
      const float ws = w < 1 ? sinf(turn * w) : ts, wc = w < 1 ? cosf(turn * w) : tc;
      p = c + round(p - c, axis, ws, wc), n = round(q.n, axis, ws, wc);
    }
    if (q.c[0] != C_LACE) s *= shadow(p.y - EYE.y + .0062f * std::max(0.f, up)) / shadow(q.p.y - EYE.y);  // it comes down with the lid
  }
  void skin(const Vtx &q, vec3 &p, vec3 &n, float &s) const {
    const vec3 r = q.p;
    if (r.x < .010f) return;
    const float az = fabsf(r.z), sd = r.z < 0 ? -1.f : 1.f;
    if ((brow != 0 || knit != 0) && r.y > .004f && r.y < .062f && az < .064f) {
      const float v = hump(r.y - .0275f, .0130f) * smooth(.064f, .050f, az), in = v * smooth(.036f, .010f, az), k = std::max(0.f, knit);
      p.y += .0046f * brow * v - .0044f * knit * in + .0010f * knit * (v - in);
      p.z -= sd * .0026f * k * in * smooth(.002f, .010f, az);
      p.x += .0012f * k * in;
      s *= 1 - .20f * k * hump(az - .0050f, .0030f) * hump(r.y - .0240f, .0090f);
    }
    if (const int l = q.c[3] - 128; q.c[3] >= M_END && (l || p.y != r.y)) {  // lids, and whatever a brow drags over the ball
      p.y += l * 1e-4f * (l < 0 ? up : low);
      const float dz = az - eyeZ, y0 = r.y - EYE.y, y1 = p.y - EYE.y, q0 = EYE_R * EYE_R - y0 * y0 - dz * dz, q1 = EYE_R * EYE_R - y1 * y1 - dz * dz;
      if (q1 > 0) {  // what lay on the ball slides over it, the rest is pushed out of its way; the fold above the lid smooths out
        const float b1 = EYE.x + sqrtf(q1) + .0006f * std::max(0.f, up) * (l < 0), off0 = q0 > 0 ? r.x - EYE.x - sqrtf(q0) : 1, hug = 1 - smooth(.0016f, .0040f, off0),
                    off = off0 > 0 && off0 < .0016f ? lerp(off0, .0016f, smooth(0, .0012f, fabsf(p.y - r.y))) : off0;
        const float on = lerp(std::max(p.x, b1 + .0014f), b1 + off, hug);
        p.x = l ? on : std::max(p.x, on);  // skin that only the brow moves is never pulled in
        if (l < 0 && up > 0) n = norm(lerp(n, vec3{p.x - EYE.x, y1, sd * dz} / EYE_R, .8f * hug * up));
      }
    }
    const float my = r.y - MOUTH_Y, k = jaw * (q.c[2] / 255.f);
    if (my > -.036f && my < .036f && az < .058f && r.x > .04f) {
      const float m = hump(my, .0150f), w = m * smooth(.052f, .026f, az), corner = m * hump(az - .031f, .0115f);
      p.z += r.z * w * ((lips < 0 ? .26f : .10f) * lips - .10f * jaw);
      p.x -= lips < 0 ? lips * .0050f * w * hump(az, .024f) : .0012f * lips * w;
      p.y += .0034f * smile * corner + .0032f * (jaw - k) * hump(my - .003f, .011f) * smooth(.030f, .014f, az);
      p.z += sd * .0022f * smile * corner;
    }
    if (k > 0) {
      const float a = k * .22f, c = 1 - a * a * .5f, t = a * (1 - a * a / 6), x = p.x - HINGE.x, y = p.y - HINGE.y, nx = n.x;
      p.x = HINGE.x + x * c + y * t, p.y = HINGE.y + y * c - x * t;
      n.x = nx * c + n.y * t, n.y = n.y * c - nx * t;
    }
  }
};
static void stampHead(MB &m, const Mesh &t, const mat4 &X, const Finish *pal, const Growth &g, const Mien *e = nullptr) {  // like stamp, but on skin one thing passes into the other
  auto &o = *m.out;
  const uint32_t b = (uint32_t)o.v.size();
  o.v.resize(b + t.v.size());
  Vtx *d = &o.v[b];
  const Finish &skin = pal[C_SKIN], &lip = pal[C_LIP];
  static const auto lift = [] {  // the shader darkens what is overgrown; a grown beard has its own colour and makes up for it
    std::array<float, 256> t{};
    for (int i = 0; i < 256; i++) t[i] = powf(1 - .47f * i / 255.f, -.4545f);
    return t;
  }();
  for (const Vtx &q : t.v) {
    vec3 p = q.p, n = q.n, c;
    float s = q.c[1] / 180.f, rough;
    const Finish &f = pal[q.c[0]];
    if (q.c[0] == C_SKIN || q.c[0] == C_BROW) {
      if (e) e->skin(q, p, n, s);
      c = skin.col;
      float blood = q.m[0] * (.6f / 127), grown, cover;
      if (q.m[0] > 127) {
        const float k = (q.m[0] - 128) / 127.f;
        c = lerp(c, lip.col, k);
        blood = k * (lip.rough * 2 - 1);
      }
      if (q.c[0] == C_BROW) {
        grown = q.m[1] / 255.f;
        c = lerp(c, g.brow, grown);
      } else {
        const float crop = q.m[3] * g.crop, hair = std::max(q.m[1] * g.beard, q.m[2] * g.goat);
        grown = std::max(crop, hair) / 255.f;
        cover = crop > hair ? .84f : g.cover;
        c = lerp(c, g.col, grown * cover);
        if (hair > crop) p += n * (g.thick * grown);
      }
      c = c * lift[(int)(grown * 255)];
      if (e && q.c[3] < M_END) {
        const int part = q.c[3];
        const float side = std::min(1.f, fabsf(q.p.z) / MOUTH);
        if (part == M_TIP || part == M_THROAT) p.y -= e->bite * (1 - side * side * side) + e->open * (1 - side) * (q.p.y - MOUTH_Y + .0004f);  // in an even curve, whatever the lip does
        if (part == M_GUM || part == M_TIP) {
          n = norm(vec3{1, -.25f, q.p.z * 24});
          c = lerp(vec3{.05f, .02f, .016f}, vec3{.64f, .575f, .49f}, smooth(1.f, .40f, side));
        } else {  // lit from below: no sky shines into a mouth
          n = norm(lerp(n, vec3{.45f, -.90f, 0}, e->open));
          c = lerp(c * s, part == M_DARK && q.c[2] > 127 ? vec3{.13f, .034f, .029f} : vec3{.040f, .011f, .009f}, e->open), s = 1;
        }
      }
      rough = .5f + .5f * (blood * (1 - grown) - grown);
    } else {
      if (e) e->ball(q, p, n, s);
      c = q.m[1] ? lerp(f.col, skin.col, q.m[1] / 255.f) : f.col;
      rough = f.rough;
    }
    *d++ = {xform(X, p), xdir(X, n), q.uv, {MB::b8(c.x * s), MB::b8(c.y * s), MB::b8(c.z * s), 255}, {f.mat, MB::b8(rough), 0, MB::b8(f.param)}};
  }
  const size_t k = o.i.size();
  o.i.insert(o.i.end(), t.i.begin(), t.i.end());
  for (uint32_t *i = &o.i[k], *e = i + t.i.size(); i < e; i++) *i += b;
}
static int faceIndex(const Look &L) { return L.face >= FC_DEX && L.face < FC_END ? L.face + 8 : (L.face & 7) + 8 * L.fem; }
static vec3 headOff(vec3 p, float t) { return p + norm(p - vec3{-.008f, std::min(p.y, .02f), 0}) * t; }
static vec3 skullAt(vec3 d) {  // where a ray from the middle of the skull comes out
  const vec3 c{0, .030f, 0};
  float lo = .02f, hi = .20f;
  for (int i = 0; i < 14; i++) {
    const float r = (lo + hi) * .5f;
    const vec3 p = c + d * r, q = headP(atan2f(p.z, p.x), clampf(p.y, -.126f, .134f));
    (p.y < .134f && p.x * p.x + p.z * p.z < q.x * q.x + q.z * q.z ? lo : hi) = r;
  }
  return c + d * lo;
}
// Normals of a grid of w columns and h rows laid at vertex b, turned away from the middle of the head. ring: its first and last column are the same.
static void gridNormals(Mesh &o, uint32_t b, int w, int h, bool ring) {
  auto P = [&](int i, int j) { return o.v[b + j * w + i].p; };
  for (int j = 0; j < h; j++)
    for (int i = 0; i < w; i++) {
      int i0 = i - 1, i1 = i + 1, j0 = j, j1 = j;
      if (i0 < 0) i0 = ring ? w - 2 : 0;
      if (i1 >= w) i1 = ring ? 1 : w - 1;
      while (j0 > 0 && (j0 == j || len(P(i, j0) - P(i, j)) < 3e-4f)) j0--;
      while (j1 < h - 1 && (j1 == j || len(P(i, j1) - P(i, j)) < 3e-4f)) j1++;
      vec3 n = cross(P(i, j1) - P(i, j0), P(i1, j) - P(i0, j)), out = P(i, j) - vec3{-.01f, .02f, 0};
      if (len(n) < 1e-10f) n = out;
      if (dot(n, out) < 0) n = -n;
      o.v[b + j * w + i].n = norm(n);
    }
}
static void gridFaces(Mesh &o, uint32_t b, int w, int h) {
  for (int j = 0; j + 1 < h; j++)
    for (int i = 0; i + 1 < w; i++) {
      const uint32_t k = b + j * w + i;
      for (uint32_t x : {k, k + w, k + w + 1, k, k + w + 1, k + 1}) o.i.push_back(x);
    }
}
static float locks(float x) {  // -1 .. 1, uneven strands beside each other: rounded tops, narrow gaps between them
  const float k = floorf(x), f = x - k;
  auto h = [](float n) { const float v = sinf(n * 127.1f) * 43758.5f; return v - floorf(v); };
  const float c = .5f + .3f * (h(k) - .5f), a = .55f + .45f * h(k + 31), d = fabsf(f - c) / (f < c ? c : 1 - c);
  return a * (1 - d * d * d * 1.6f) - .2f;
}
static float wander(float x) { return sinf(x) * .6f + sinf(x * 1.73f + 2) * .4f; }
// Hair: a shell over the skull. It takes root in rows of skin with stubble on it, so no edge shows where it begins, and it lies in locks. cut: variations,
// see CUTS. under: worn beneath a hat, so flat. A vertex of slot C_SKIN is scalp, m[3] of it overgrown; m[1] of the others mixes in the scalp between locks.
static const int CUTS[10] = {4, 2, 2, 1, 2, 4, 1, 1, 2, 1};
static Mesh HAIR[10][4][2][3];
static const Mesh &hairMesh(int type, int cut, bool under, int q) {
  static std::mutex made_;
  const std::lock_guard<std::mutex> one(made_);
  cut %= CUTS[type];
  Mesh &o = HAIR[type][cut][under][q];
  if (!o.v.empty()) return o;
  const int nu = q == 2 ? 76 : q ? 44 : 14;
  auto vtx = [&](vec3 p, vec2 uv, int slot_, float shade, float crop = 0, float scalp = 0) {
    Vtx v{};
    v.p = p;
    v.uv = uv;
    v.c[0] = (uint8_t)slot_;
    v.c[1] = MB::b8(shade * (180 / 255.f));
    v.c[3] = 128;
    v.m[1] = MB::b8(slot_ == C_SKIN ? 0 : scalp);
    v.m[3] = MB::b8(crop);
    o.v.push_back(v);
  };
  // ---- braids laid against the head, from the forehead to the nape
  if (type == 7) {
    const int rows = 11, n = q == 2 ? 26 : q ? 12 : 5, m = q == 2 ? 5 : q ? 4 : 2;
    for (int r = 0; r < rows; r++) {
      const float side = fabsf(r - (rows - 1) * .5f) / ((rows - 1) * .5f), k = tanf((r - (rows - 1) * .5f) / ((rows - 1) * .5f) * 1.10f), b0 = lerp(.60f, .80f, side), b1 = lerp(3.72f, 3.45f, side);
      const uint32_t b = (uint32_t)o.v.size();
      vec3 line[29];
      for (int j = 0; j < n + 3; j++) {
        const float be = lerp(b0, b1, (j - 1.f) / n);
        line[j] = skullAt(norm({cosf(be), sinf(be), k}));
      }
      for (int j = 0; j <= n; j++) {
        const float t = (float)j / n, be = lerp(b0, b1, t);
        const vec3 c = line[j + 1], al = norm(line[j + 2] - line[j]), up = norm(headOff(c, 1) - c), sd = norm(cross(al, up));
        const float bead = q == 2 ? (j % 2 ? 1.f : .74f) : 1, w = .0080f * lerp(.55f, 1.f, sinf(PI * sat(t * .96f + .02f))) * (.75f + .25f * bead), hgt = (under ? .004f : .0062f) * bead * smooth(0, .06f, t) * smooth(1.02f, .92f, t);
        for (int i = 0; i < m; i++) {
          const float a = PI * i / (m - 1);
          vtx(c + sd * (cosf(a) * w) + up * (sinf(a) * hgt + (i == 0 || i == m - 1 ? -.0012f : 0)), {a * .006f + r, t * .30f}, C_HAIR, (.70f + .35f * sinf(a)) * (.8f + .25f * bead));
        }
      }
      for (int j = 0; j <= n; j++)
        for (int i = 0; i < m; i++) {
          Vtx &v = o.v[b + j * m + i];
          const vec3 c = lerp(o.v[b + j * m].p, o.v[b + j * m + m - 1].p, .5f), up = norm(headOff(c, 1) - c);
          v.n = norm(v.p - c + up * .002f);
        }
      gridFaces(o, b, m, n + 1);
    }
    return o;
  }
  const bool part = (type == 0 && cut == 0) || (type == 5 && cut == 1) || (type == 1 && cut == 1), centre = type == 1 && cut == 0, back = (type == 0 && cut == 2) || type == 4 || type == 9,
             bald = type == 8 && cut == 1;
  const float zp = part ? .030f : 0;  // where it is parted
  // the shell: rows of scalp first, then hair up to the crown
  auto edge = [&](float a, float th) {  // height at which it begins
    float y = hairline(a);
    if (type == 8) {
      static const float T0[][2] = {{0, .0970f}, {.22f, .0985f}, {.42f, .1070f}, {.62f, .1090f}, {.82f, .0970f}, {1.0f, .075f}, {1.14f, .038f}, {1.26f, -.006f}};
      if (a < 1.26f) y = cut ? std::max(y, lerp(y, .024f, smooth(1.24f, 1.08f, a))) : curve(T0, 8, a);
    }
    return y + .0030f * wander(th * 17 + 3) * smooth(0, .3f, a) * smooth(PI, 2.8f, a) * (1 - .8f * hump(a - 1.55f, .4f)) * (q > 0);
  };
  auto fringe = [&](float a, float th) {  // how far it falls over the forehead on average
    const float w = smooth(.92f, .70f, a);
    if (under) return type == 5 && cut == 0 ? .034f * w : type == 0 && cut == 1 ? .010f * w : 0.f;
    if (type == 5 && cut == 0) return std::max(0.f, hairline(a) - .0425f) * smooth(1.10f, 1.03f, a);  // cut level
    if (type == 5 && cut == 2) return .024f * smooth(-.15f, .75f, th) * smooth(1.1f, .8f, a);
    if (type == 0 && cut == 1) return .0135f * w;
    if (type == 0 && cut == 3) return .0190f * w * (.70f + .30f * sinf(th * 3 + 1));
    if (type == 6) return .0095f * w;
    return 0.f;
  };
  // Of a fringe only the upper part belongs to the shell. It thins out into locks that are laid over its edge further down.
  static const struct {
    int n;
    float shell, len0, len1, w0, w1, tip0, tip1, sway, drift, fade;  // locks; how much is shell; how long, how wide, how blunt they are; how far they swing; how thin the tips get
  } FR[] = {{17, .30f, .60f, 1.25f, .14f, .27f, .18f, .45f, .05f, .02f, .60f}, {15, .25f, .45f, 1.35f, .15f, .32f, .10f, .30f, .11f, .05f, .55f},
            {15, .20f, .60f, 1.60f, .12f, .24f, .10f, .25f, .06f, 0, .60f},    {19, .72f, .95f, 1.03f, .17f, .26f, .60f, .80f, .015f, 0, .35f}, {14, .60f, .70f, 1.20f, .16f, .30f, .20f, .45f, .05f, .11f, .50f}};
  const auto &fr_ = FR[type == 6 ? 2 : type == 0 ? cut == 3 : cut == 0 ? 3 : 4];
  static const float L2[] = {0, 0, 0, 0, .05f, .10f, .15f, .20f, .25f, .31f, .37f, .43f, .50f, .57f, .64f, .72f, .80f, .88f, .95f, 1}, L1[] = {0, 0, 0, 0, .08f, .16f, .24f, .33f, .43f, .54f, .66f, .79f, .91f, 1}, L0[] = {0, 0, 0, 0, .2f, .4f, .65f, 1};
  static const float V2[] = {0, 0, 0, 0, .04f, .10f, .17f, .25f, .34f, .44f, .55f, .66f, .77f, .87f, .95f, 1}, V1[] = {0, 0, 0, 0, .07f, .17f, .30f, .45f, .62f, .80f, .93f, 1}, V0[] = {0, 0, 0, 0, .22f, .55f, 1};
  const bool curls = type == 5 && cut == 3, falls = type == 1 || (type == 5 && !curls);
  const float *V = falls || curls ? (q == 2 ? L2 : q ? L1 : L0) : q == 2 ? V2 : q ? V1 : V0;
  const int nv = falls || curls ? (q == 2 ? 20 : q ? 14 : 8) : q == 2 ? 16 : q ? 12 : 7;
  const uint32_t b = (uint32_t)o.v.size();
  std::vector<float> ths(nu + 1);
  for (int i = 0; i <= nu; i++) {
    const float t = (float)i / nu * 2 - 1;
    ths[i] = PI * t * (.70f + .30f * t * t);  // closer together over the forehead
  }
  if (falls)  // the front edge of hanging hair runs between two columns
    for (float s : {-1.f, 1.f}) {
      int i = nu / 2;
      while (fabsf(ths[i]) < 1.02f) i += (int)s;
      ths[i] = s * 1.04f;
      ths[i - (int)s] = s * 1.00f;
    }
  else if (q)  // so do the sideburns
    for (float s : {-1.f, 1.f})
      for (float at : {1.205f, 1.41f, 1.485f}) {
        int i = nu / 2;
        while (fabsf(ths[i + (int)s] - s * at) < fabsf(ths[i] - s * at)) i += (int)s;
        ths[i] = s * at;
      }
  o.v.reserve((nu + 1) * nv + (q == 2 ? 900 : q ? 400 : 60)), o.i.reserve(o.v.capacity() * 6);
  std::vector<vec3> cols(nu + 1);  // of every column: where it begins, how long its fringe is, the length of the lock it ends in
  for (int i = 0; i <= nu; i++) {
    const float th = ths[i], a = fabsf(th);
    cols[i] = {edge(a, th), fringe(a, th), q && falls && a > 1.02f ? locks(th * 8.5f + 9) * smooth(PI, 2.9f, a) : 0};
  }
  for (int j = 0; j < nv; j++) {
    const float v = V[bald && j == nv - 3 ? j - 1 : j], climb = 1 - powf(1 - v, 1.55f), climbs = 1 - powf(1 - v, 1.45f);
    for (int i = 0; i <= nu; i++) {
      const float th = ths[i], a = fabsf(th), even = smooth(PI, 2.9f, a), y0 = cols[i].x, fr = cols[i].y * (q ? fr_.shell : .8f), falling = q ? smooth(.002f, .008f, cols[i].y) : 0, hang = falls && a > 1.02f;
      const float top = bald ? std::max(y0 + .010f, lerp(.022f, .090f, smooth(1.15f, 2.1f, a))) : .1339f;
      float y = lerp(y0, std::max(top, y0), climb);
      if (j < 4) y += j == 0 ? -.0050f - .55f * falling * (cols[i].y - fr) : j == 1 ? -.35f * falling * (cols[i].y - fr) : .0045f;
      y -= fr * (1 - smooth(0, .34f, v)) * (j < 4 ? 1 : .9f);
      if (hang) {
        const float tip = cols[i].z, fro = smooth(1.6f, 1.05f, a);
        const float bot = type == 1 ? lerp(-.215f, cut ? -.140f : -.175f, fro) - .014f * tip : lerp(-.084f, cut == 1 ? -.110f : -.094f, fro) - .006f * tip;
        y = lerp(bot + .0015f * std::min(j, 2), .1339f, climbs);
      }
      const vec3 s = headP(th, clampf(y, -.055f, .1339f));
      const float rise = smooth(0, .30f, v), z = s.z;
      // along which way the strands run, and how the shell swells
      float across = th * .085f, along = y, t = .008f, wide = 90, deep = .0016f, sh = 1, scalp = 0;
      if (part || centre) {
        const float k = smooth(1.7f, 2.5f, a);
        across = lerp(s.x + .3f * fabsf(z) * smooth(.03f, .09f, s.x), .10f + fabsf(z), k);
        along = y - fabsf(z - zp) * smooth(.02f, .10f, y);
      } else if (back) {
        across = atan2f(fabsf(z), y + .03f) * .10f;
        along = s.x;
        if (type != 0) across = atan2f(fabsf(z), y - .048f) * .07f, along = hypotf(z, y - .048f) + .5f * s.x;  // to where it is tied
        const float k = type ? 0 : smooth(.03f, -.02f, y) * smooth(1.7f, 2.4f, a);
        across = lerp(across, fabsf(z), k), along = lerp(along, y, k);
      }
      const float strand = across * wide, lock = q ? locks(strand + wander(along * 21 + across * 9) * .5f) * even * (part ? 1 - hump(a - 2.1f, .40f) : 1) : 0;
      switch (type) {
        case 0:
          if (cut == 0) t = .0075f + .0085f * smooth(.05f, .11f, y) + .0070f * hump(th + .35f, .55f) * smooth(.085f, .105f, y);
          if (cut == 1) t = .0050f + .0065f * smooth(.04f, .11f, y), deep = .0022f;
          if (cut == 2) t = .0060f + .0080f * smooth(.05f, .11f, y) + .0060f * hump(a, .6f) * hump(y - .105f, .02f);
          if (cut == 3) t = .0085f + .0105f * smooth(.03f, .11f, y), deep = .0046f;
          break;
        case 1: t = .0115f + .0060f * smooth(.04f, .12f, y), deep = .0022f; break;
        case 2: t = cut ? .020f : .041f; break;
        case 4: case 9: t = .0050f + .0030f * smooth(.05f, .12f, y), deep = .0012f; break;
        case 5: t = .0130f + .0060f * smooth(.04f, .12f, y), deep = .0020f; break;
        case 6: t = .0070f + .0050f * smooth(.04f, .11f, y); break;
        case 8: t = .0045f + .0030f * smooth(.10f, .13f, y), deep = .0012f; break;
      }
      t *= lerp(1.f, .62f, smooth(2.0f, 2.8f, a) * smooth(.03f, -.03f, y)) * (type == 1 || type == 5 ? 1.f : lerp(.70f, 1.f, smooth(-.01f, .05f, y)));
      float lift = t * rise + deep * lock * rise;
      if (type == 6) lift += .016f * smooth(.25f, .7f, v) * smooth(1.f, .9f, v) * powf(sat(.5f + .5f * sinf(th * 11 + v * 9) * cosf(v * 17 + th * 2)), 2.f) * (1 - under);
      if (type == 0 && cut == 3 && !under) lift += .0045f * wander(th * 6 + v * 7) * rise * even;
      if (type == 2) {
        lift = t * powf(smooth(-.012f, .080f, y - y0), .8f) * (1 + (.030f * wander(th * 9 + v * 15) + (q == 2 ? .055f * sinf(th * 37 + v * 53) * sinf(v * 71 - th * 13) : 0)) * even);
        if (under) lift = std::min(lift, .034f * smooth(.055f, .0f, y) + .004f);
        across = th * .30f, along = y * 3 + v * .2f;
        sh = lerp(.80f, 1.04f, smooth(0, .4f, v));
      }
      if (curls) {  // set in curls
        const float c = sinf(v * 19 + 1.5f * sinf(th * 4) * even + .5f * sinf(th * 9)) * (.75f + .25f * lock);
        lift = rise * (.0150f + .0080f * smooth(.02f, .10f, y) + (.0036f * c + .0012f * lock) * even);
        across += .006f * sinf(v * 19 + 1.5f * sinf(th * 4) * even + 1.2f);
        sh = (.92f + .10f * c + .05f * lock) * lerp(.86f, 1, rise);
        if (under) lift = std::min(lift, .006f);
      }
      if (part) {  // drawn over from the parting to the longer side
        const float g = hump(z - zp, .0042f) * smooth(-.075f, -.045f, s.x) * smooth(.075f, .095f, y);
        lift *= 1 - .86f * g;
        scalp = .55f * g;
        sh *= 1 - .25f * g;
      }
      if (centre) {
        const float g = hump(z, .0050f) * smooth(-.085f, -.055f, s.x);
        lift *= 1 - .75f * g;
        scalp = .50f * g;
      }
      if (type == 8 && !bald) scalp = lerp(.42f, .12f, smooth(0, .5f, v)) * (.75f + .35f * lock) * smooth(1.5f, .9f, a) + .10f;  // the scalp shines through
      if (bald) scalp = .15f + .65f * std::max(smooth(.55f, .95f, v), smooth(1.35f, 1.02f, a)), lift = lerp(lift, .0010f, std::max(smooth(.5f, .87f, v), smooth(1.35f, 1.05f, a)));
      if (under && type != 2) lift = std::min(lift, .0055f);
      if (!q && !under) lift += .0075f * smooth(0, .15f, v);  // over the corners of the coarse skull
      lift = lerp(lift, type == 2 ? t : curls && !under ? .0210f : under ? .005f : bald ? .001f : type == 0 && cut == 3 ? .0180f : .0140f, smooth(.86f, 1.f, v));  // they all meet at the crown
      if (type != 2 && !curls) sh *= (.90f + .14f * lock) * lerp(.86f, 1.02f, rise);
      if (hang) {
        const float k = smooth(under ? .012f : .030f, -.070f, y), low = 1 - v, in = type == 5 ? .016f * smooth(-.045f, -.095f, y) : 0;
        vec3 d = norm(vec3{cosf(a), 0, sinf(th)}), p = headOff(s, lerp(.0065f, .0125f, smooth(1.02f, 1.40f, a)) + .0045f * lock + .0075f * hump(a - 1.66f, .30f) * hump(y + .005f, .035f) - (under ? .0075f * smooth(-.02f, .03f, y) : 0));
        vec3 f = vec3{-.020f, y, 0} + vec3{cosf(a) * (type == 1 ? .088f + .010f * smooth(-.12f, -.20f, y) : .085f - in), 0, sinf(th) * ((type == 1 ? .087f + .010f * smooth(-.08f, -.20f, y) : .087f) - in)} + d * (.0055f * lock);
        if (y > .06f) p = lerp(p, headOff(s, std::max(lift, .0016f)), smooth(.06f, .095f, y));
        if (!q) p += (d + vec3{0, .8f * smooth(.04f, .10f, y), 0}) * .008f;
        p = lerp(vec3{p.x, lerp(y, p.y, smooth(.02f, .09f, y)), p.z}, f, k);
        p.x -= .012f * smooth(1.45f, 1.05f, a) * smooth(.03f, -.05f, y) - .004f * wander(th * 5 + v * 3) * low * even;
        vtx(p, {th * .10f, y}, C_HAIR, sh * lerp(1.f, .86f, low * low));
        continue;
      }
      if (j < 4) {
        static const float L[] = {-.0014f, .0005f, .0024f, .0024f}, C[] = {0, .50f, 1, 1};
        const float k = falling * (j < 2), root = type == 8 ? .75f : 1;  // below a fringe its shadow lies on the skin
        vtx(headOff(s, j ? L[j] : lerp(L[j], -.0002f, falling)), {th * .085f, y}, j == 3 ? C_HAIR : C_SKIN, j == 3 ? sh : lerp(1.f, j ? .80f : 1.04f, k), j == 3 ? 0 : lerp(C[j], j ? .22f : 0, k) * root * (type == 8 ? .8f : 1) * (bald ? smooth(1.02f, 1.30f, a) : 1),
            j == 3 ? scalp : 0);
        if (j == 3) o.v.back().uv = {across, along};
      } else if (bald && j >= nv - 3) {
        vtx(headOff(s, .0008f - .0011f * (j - nv + 3)), {th * .085f, y}, C_SKIN, 1, lerp(.60f, 0.f, (j - nv + 3) * .5f) * smooth(1.02f, 1.30f, a));
      } else {
        int slot_ = C_HAIR;
        if (type == 6 && v > .5f && sinf(th * 11 + v * 9) * cosf(v * 17 + th * 2) > .35f) slot_ = C_TIP;
        vtx(headOff(s, std::max(lift, bald ? .0008f : .0016f)), {across, along}, slot_, sh, 0, scalp);
      }
    }
  }
  gridNormals(o, b, nu + 1, nv, true);
  for (int j = 0; j + 1 < nv; j++)
    for (int i = 0; i < nu; i++) {
      if ((j == 2 && (!falls || std::max(fabsf(ths[i]), fabsf(ths[i + 1])) < 1.02f)) || (bald && j == nv - 4)) continue;  // the same place twice: scalp up to here, hair from here on
      const uint32_t k = b + j * (nu + 1) + i;
      if (bald && std::min(fabsf(ths[i]), fabsf(ths[i + 1])) < .97f) continue;
      for (uint32_t x : {k, k + nu + 1, k + nu + 2, k, k + nu + 2, k + 1}) o.i.push_back(x);
    }
  if (q && fringe(.3f, .3f) > .002f) {
    const int m = q == 2 ? 5 : 3, n = q == 2 ? 6 : 4;  // points across and along
    const float reach = type == 5 ? 1.0f : .88f;
    auto rnd = [&](int l, int k) { const float x = sinf(l * 12.9898f + k * 78.233f + type * 3 + cut) * 43758.5f; return x - floorf(x); };
    for (int l = 0; l < fr_.n; l++) {
      const float th0 = reach * clampf((l + .5f + .7f * (rnd(l, 0) - .5f)) / fr_.n * 2 - 1, -1, 1), mean = fringe(fabsf(th0), th0);
      if (mean < .0022f) continue;
      const float end = hairline(fabsf(th0)) - mean * lerp(fr_.len0, fr_.len1, rnd(l, 1)), wide = lerp(fr_.w0, fr_.w1, rnd(l, 2)) * .5f, blunt = lerp(fr_.tip0, fr_.tip1, rnd(l, 3)), sway = fr_.sway * (rnd(l, 4) * 2 - 1) + fr_.drift, tone = lerp(.88f, 1.05f, rnd(l, 5));
      int c = 0;
      while (c < nu - 1 && ths[c + 1] < th0) c++;
      // it leaves the shell where that is thick
      int j = 4;
      while (j < nv - 2 && o.v[b + j * (nu + 1) + c].p.y < cols[c].x - fr_.shell * mean + (under ? .008f : .017f)) j++;
      const Vtx v1 = o.v[b + j * (nu + 1) + c], v2 = o.v[b + j * (nu + 1) + c + 1];
      const vec3 from = lerp(v1.p, v2.p, .5f), n0 = norm(v1.n + v2.n), n1 = norm(cross(headP(th0, end + .006f) - headP(th0, end), headP(th0 + .05f, end) - headP(th0 - .05f, end)));  // its light is that of the shell first, of the forehead last
      const float shade = (v1.c[1] + v2.c[1]) / 360.f;
      const float thick = len(from - headP(th0, from.y)), start = std::min(from.y, .125f);
      const uint32_t v0 = (uint32_t)o.v.size();
      for (int k = n - 1; k >= 0; k--)
        for (int i = 0; i < m; i++) {
          const float t = (float)k / (n - 1), u = (float)i / (m - 1) * 2 - 1, y = lerp(start, end, t) + (t > .9f ? .0012f * u * u : 0), th = th0 + sway * t * t + u * wide * lerp(1.f, blunt, powf(t, 1.7f));
          const vec3 p = headP(th, y), d = norm(headOff(p, 1) - p);
          const float lift = lerp(thick * (k ? .96f : .80f), .0012f, powf(t, .85f)) + (.0011f - .0018f * u * u) * (1 - .6f * t) + .0003f * (l % 3) * t;  // neighbours lie over each other
          vtx(p + d * std::max(lift, .0006f), {th * .085f, y}, C_HAIR, lerp(shade, tone * .94f, smooth(0, .6f, t)) * (1 - .16f * u * u * t), 0, fr_.fade * smooth(.60f, 1.f, t) + .22f * u * u * smooth(.35f, 1.f, t));
          o.v.back().n = norm(lerp(n0, dot(n1, d) < 0 ? -n1 : n1, .75f * t) + vec3{-sinf(th), 0, cosf(th)} * (.38f * u * smooth(0, .4f, t)));
        }
      gridFaces(o, v0, m, n);
    }
  }
  MB mb(&o);
  auto tail = [&](const Ring *g, int n, int seg, float u, float v) {
    const size_t v0 = o.v.size();
    mb.loft(g, n, seg);
    if (under)  // tied lower, out of the way of a brim
      for (size_t i = v0; i < o.v.size(); i++) o.v[i].p += vec3{.021f, -.050f, 0};
    metres(o, v0, u, v);
    for (size_t i = v0; i < o.v.size(); i++) {
      Vtx &x = o.v[i];
      const float k = locks(x.uv.x / u * 7);
      if (q) x.p += x.n * (.0030f * k), x.c[1] = (uint8_t)clampf(x.c[1] * (.93f + .14f * k), 1, 255);
      x.c[3] = 128;
      x.m[1] = x.m[3] = 0;
    }
  };
  if (type == 4) {
    Ring g[] = {{{-.092f, .046f, 0}, {.004f, .012f, 0}, {0, 0, .013f}, slot(C_HAIR, .7f)},  {{-.108f, .050f, 0}, {.003f, .011f, 0}, {0, 0, .011f}, slot(C_HAT2)},
                {{-.116f, .050f, 0}, {.004f, .012f, 0}, {0, 0, .012f}, slot(C_HAT2)},       {{-.132f, .040f, 0}, {.011f, .017f, 0}, {0, 0, .020f}, slot(C_HAIR, 1.05f)},
                {{-.146f, .008f, 0}, {.019f, .006f, 0}, {0, 0, .024f}, slot(C_HAIR, 1.05f)}, {{-.147f, -.042f, 0}, {.019f, 0, 0}, {0, 0, .023f}, slot(C_HAIR)},
                {{-.138f, -.095f, 0}, {.014f, 0, 0}, {0, 0, .017f}, slot(C_HAIR, .92f)},     {{-.130f, -.138f, 0}, {.004f, 0, 0}, {0, 0, .006f}, slot(C_HAIR, .8f)}};
    if (cut == 0) tail(g, 8, q == 2 ? 18 : q ? 12 : 6, .14f, .22f);
    else {  // a plait
      Ring r[14];
      const int n = q == 2 ? 14 : q ? 11 : 5;
      for (int i = 0; i < n; i++) {
        const float t = (float)i / (n - 1), w = lerp(.0165f, .008f, t) * (i % 2 ? 1.f : .74f) * (i == n - 1 ? .4f : 1);
        r[i] = {{lerp(-.100f, -.128f, sqrtf(t)) + (i % 4 < 2 ? .002f : -.002f), lerp(.046f, -.165f, t), 0}, {w * .75f, w * .35f, 0}, {0, 0, w}, slot(C_HAIR, i % 2 ? 1.05f : .72f)};
      }
      tail(r, n, q == 2 ? 12 : q ? 9 : 5, .10f, .25f);
    }
  }
  if (type == 9) {
    Ring g[7];
    for (int i = 0; i < 7; i++) {  // wound up
      const float t = i / 6.f, w = sinf(PI * lerp(.10f, .97f, t));
      g[i] = {{lerp(-.090f, -.146f, t), lerp(.046f, .058f, t), 0}, {.006f * w, .032f * w, 0}, {0, 0, .034f * w}, slot(C_HAIR, i == 0 ? .6f : .94f + .1f * (i % 2))};
    }
    tail(g, 7, q == 2 ? 20 : q ? 14 : 7, .20f, .05f);
  }
  return o;
}
// Head, neck, hair and hat of a figure too small for features: a grid of a few columns and rows whose points are pushed out where something grows or sits on them.
static const Mesh &smallHead(int hair, int cut, int hat, bool back, bool fem, bool tiny) {
  static std::mutex made_;
  const std::lock_guard<std::mutex> one(made_);
  static Mesh M[10][2][9][2][2][2];
  Mesh &o = M[hair][cut][hat][back][fem][tiny];
  if (!o.v.empty()) return o;
  static const float A2[] = {0, .46f, .98f, 1.50f, 2.20f, PI}, A3[] = {.62f, 1.30f, 2.15f, PI}, Y2[] = {-.1225f, -.0705f, -.030f, .0060f, .046f, .088f, .118f, .1335f}, Y3[] = {-.1200f, -.020f, .068f, .108f, .1335f}, H3[] = {-.1200f, .026f, .045f, .108f, .1335f},
                     GROWS[] = {.014f, .015f, .040f, .001f, .008f, .017f, .017f, .008f, .007f, .008f};
  const float *A = tiny ? A3 : A2, *Y = tiny ? (hat && hat != 5 ? H3 : Y3) : Y2, fat = tiny ? 1.07f : 1.03f, crown[] = {0, .160f, .152f, .149f, .158f, .150f, .130f, .176f, .205f};
  const int na = tiny ? 4 : 6, ny = tiny ? 5 : 8, w = 2 * na - (tiny ? 0 : 1), half = w / 2;
  const bool falls = hair == 1 || hair == 5, bald = hair == 8 && cut;
  const float bot = hair == 1 ? -.205f : -.098f;
  for (int j = 0; j < ny; j++)
    for (int i = 0; i < w; i++) {
      const int k = i - half;
      const float a = tiny ? A[k < 0 ? -k - 1 : k] : A[abs(k)], th = k < 0 ? -a : a, y0 = Y[j];
      float y = y0, push = 0, shade = 1;
      int c = C_SKIN;
      const bool bangs = hair == 5 && cut, grown = y > (bangs && a < 1 ? .035f : hair == 8 && a < 1.2f ? .092f : hairline(a) - .004f);
      if (grown || (falls && a > 1.2f)) {
        c = hair == 3 ? C_LACE : hair == 8 && a < 1.7f && y > .05f ? C_LACE : C_HAIR;
        push = GROWS[hair];
        if (bald && y > .08f) c = C_SKIN, push = 0;
        if (falls && a > 1.2f && y < .03f) y = lerp(.03f, bot, sat((.03f - y) / .15f)), shade = lerp(1.f, .86f, sat((.03f - y) / .2f));
      } else if (y < -.060f && a < 1.2f)
        c = a < .1f ? (y > -.1f ? C_LIP : C_TIP) : a > .7f && y > -.1f ? C_SKIN : C_BROW;
      if (!tiny && j == 3 && fabsf(a - .46f) < .01f) c = C_IRIS;
      if (tiny && j == 1 && a < 1) shade = .90f;  // eyes and nose, taken together
      if (y0 < -.11f) shade *= .85f;
      vec3 p = headP(th, clampf(y, -.126f, .1335f));
      if (falls && y < .03f && c == C_HAIR) {
        p = headP(th, std::max(y, .0f));
        p.y = y;
        if (hair == 1 && y < -.1f) p.x -= .012f;
      }
      if (hat == 5) {  // hood
        if (a > .9f || y0 > .06f) c = C_HAT, push = a > 1.2f ? .024f : .014f, shade = 1, p = headP(th, std::max(y0, -.03f)), p.y = y0;
        if (y0 > .13f) p = {-.01f, .148f, 0};
      } else if (hat && y0 > .03f) {
        const bool last = j == ny - 1, high = j == ny - 2;
        c = hat == 6 && y0 < .06f ? C_HAT2 : C_HAT, shade = 1;
        push = hat == 7 ? .020f : hat == 1 ? .013f : hat == 6 ? (y0 < .06f ? .011f : .026f) : hat == 8 ? (y0 < .06f ? .014f : .034f) : .010f;
        p = headP(th, .045f);
        p = p * (last ? 0.f : high ? (hat == 6 || hat == 8 ? .98f : hat == 4 || hat == 3 ? .88f : .80f) : 1.f);
        p.y = last ? crown[hat] : high ? lerp(.080f, crown[hat], hat == 6 || hat == 8 ? .93f : .72f) : y0 < .06f ? .040f + p.x * .08f : lerp(.05f, crown[hat], .42f);
      } else if (y0 > .13f)
        p = {-.008f, .1335f, 0};
      if (fem) p.z *= 1 - .070f * smooth(-.030f, -.075f, y0) * (c != C_HAIR);
      const vec3 out = norm(vec3{p.x + .008f, y0 > .1f ? p.y - .03f : 0, p.z});
      p += out * push;
      Vtx v{};
      v.p = {(p.x + .008f) * fat - .008f, p.y, p.z * fat};
      v.uv = {th * .085f, p.y};
      v.c[0] = (uint8_t)c;
      v.c[1] = MB::b8(shade * (180 / 255.f));
      o.v.push_back(v);
    }
  // closed at the back
  {
    std::vector<Vtx> g;
    for (int j = 0; j < ny; j++) {
      for (int i = 0; i < w; i++) g.push_back(o.v[j * w + i]);
      if (tiny) g.push_back(o.v[j * w]);
    }
    o.v = g;
  }
  const int cols = w + tiny;
  gridNormals(o, 0, cols, ny, true);
  for (int j = 0; j + 1 < ny; j++)
    for (int i = 0; i + 1 < cols; i++) {
      const uint32_t k = j * cols + i;
      for (uint32_t x : {k, k + cols + 1, k + 1}) o.i.push_back(x);
      if (j + 2 < ny)
        for (uint32_t x : {k, k + cols, k + cols + 1}) o.i.push_back(x);
    }
  MB b(&o);
  b.st = S(slot(C_SKIN, .86f));
  const float nr = fem ? .044f : .053f;
  b.cyl({-.030f, -.200f, 0}, {-.014f, -.055f, 0}, nr * 1.15f, nr, tiny ? 3 : 6, false);
  if (hair == 4 && hat != 5 && !(tiny && hat)) {
    const vec3 d = hat ? vec3{.020f, -.050f, 0} : vec3{};
    b.st = S(slot(C_HAIR));
    b.cyl(vec3{-.105f, .050f, 0} + d, vec3{-.146f, -.010f, 0} + d, .014f, .024f, tiny ? 3 : 5, false);
    b.cyl(vec3{-.146f, -.010f, 0} + d, vec3{-.132f, -.135f, 0} + d, .024f, .008f, tiny ? 3 : 5, false);
  }
  if (hair == 9 && hat != 5 && !(tiny && hat)) {
    b.st = S(slot(C_HAIR));
    b.ball({-.122f, hat ? .0f : .052f, 0}, {.030f, .034f, .034f}, tiny ? 4 : 6, tiny ? 2 : 4);
  }
  if (hat == 3 || hat == 4) {
    const int n = tiny ? 6 : 12;
    b.st = S(slot(C_HAT, .95f));
    const uint32_t k = (uint32_t)o.v.size();
    for (int i = 0; i <= n; i++) {
      const float a = TAU * i / n;
      const vec3 p = headP(a, .045f), d = norm(vec3{p.x, 0, p.z});
      const float y = hat == 3 ? .046f : .050f, lo = hat == 3 ? .028f : .054f;
      b.vert({p.x + d.x * .010f, y, p.z + d.z * .010f}, {0, 1, 0}, {0, 0});
      b.vert({p.x + d.x * .062f, lo + p.x * .04f, p.z + d.z * .062f}, norm(vec3{d.x * .4f, 1, d.z * .4f}), {0, 0});
    }
    for (int i = 0; i < n; i++) b.tri(k + 2 * i, k + 2 * i + 1, k + 2 * i + 3), b.tri(k + 2 * i, k + 2 * i + 3, k + 2 * i + 2);
  }
  if (hat == 2 || hat == 6 || hat == 7) {  // peak
    const float s = hat == 2 && back ? -1.f : 1.f, len_ = hat == 2 ? .078f : hat == 6 ? .050f : .034f;
    const int n = tiny ? 2 : 4;
    b.st = S(slot(hat == 7 ? C_HAT : C_HAT2));
    const uint32_t k = (uint32_t)o.v.size();
    for (int i = 0; i <= n; i++) {
      const float a = (2.f * i / n - 1) * 1.0f, c = cosf(a);
      const vec3 p = headP(a, .045f);
      b.vert({s * (p.x + .006f), .046f - .018f * (1 - c), p.z * 1.06f}, {0, 1, 0}, {0, 0});
      b.vert({s * (p.x + .008f + len_ * sqrtf(std::max(0.f, c * 1.7f - .7f))), .036f - .030f * (1 - c), p.z * 1.08f}, {s * .3f, 1, 0}, {0, 0});
    }
    for (int i = 0; i < n; i++) b.tri(k + 2 * i, k + 2 * i + 1, k + 2 * i + 3), b.tri(k + 2 * i, k + 2 * i + 3, k + 2 * i + 2);
  }
  return o;
}
// Spectacles: two rims bridged over the nose and arms that end behind the ears. Clear lenses are left out, so the eyes show.
static const Mesh &specsMesh(int style, int q) {
  static std::mutex made_;
  const std::lock_guard<std::mutex> one(made_);
  static Mesh M[SP_N][3];
  Mesh &o = M[style][q];
  if (!o.v.empty()) return o;
  MB b(&o);
  static const float A[] = {.0215f, .0195f, .0232f, .0268f, .0245f, .0270f}, Bh[] = {.0140f, .0178f, .0152f, .0225f, .0178f, .0222f}, Pw[] = {.62f, 1.f, .66f, .72f, .62f, .82f},
                     Th[] = {.0009f, .0009f, .0016f, .0017f, .0019f, .0009f}, Cy[] = {.0020f, .0010f, .0020f, -.0030f, .0010f, -.0030f};
  const float w = A[style], hh = Bh[style], pw = Pw[style], r = Th[style] * (q == 2 ? 1.f : q ? 1.15f : 1.5f);
  const int n = q == 2 ? 26 : q ? 14 : 8, m = q == 2 ? 5 : q ? 3 : 2;
  const bool dark = style >= SP_SUN, thick = r > .0015f;
  auto at = [&](float s, float a, float k) {  // a point of the lens, k from its middle to the rim
    const float c = cosf(a), d = sinf(a);
    float z = sgn(c) * powf(fabsf(c), pw) * w * k, y = sgn(d) * powf(fabsf(d), pw) * hh * k;
    if (style == SP_AVIATOR) z *= 1 - .20f * sat(-y / hh) * (z > 0 ? -.2f : 1), y -= .002f * z / w;
    else if (style != SP_ROUND) z *= 1 + .06f * y / hh;
    const float zz = z + w + (thick ? .0100f : .0110f);
    return vec3{.0975f - 1.9f * zz * zz, Cy[style] + y, s * zz};
  };
  for (float s : {-1.f, 1.f}) {
    const uint32_t v0 = (uint32_t)o.v.size();
    for (int i = 0; i <= n; i++) {
      const float a = TAU * i / n;
      const vec3 p = at(s, a, 1), t = norm(at(s, a + .1f, 1) - at(s, a - .1f, 1)), f{1, 0, 0}, sd = norm(cross(t, f));
      for (int k = 0; k <= m; k++) {
        const float g = TAU * k / m;
        const vec3 d = sd * cosf(g) + f * sinf(g);
        b.st = S(slot(C_TRIM));
        b.vert(p + d * (r * (style == SP_PLASTIC || style == SP_SUN ? 1 + .35f * sinf(a) : 1)), d, {0, 0});
      }
    }
    gridFaces(o, v0, m + 1, n + 1);
    if (dark) {
      b.st = S(slot(C_SOLE));
      const uint32_t c = b.vert(at(s, 0, 0) + vec3{.0008f, 0, 0}, {1, 0, s * .15f}, {0, 0});
      for (int i = 0; i <= n; i++) {
        const vec3 p = at(s, TAU * i / n, 1);
        b.st = S(slot(C_SOLE, style == SP_AVIATOR ? lerp(1.7f, .8f, sat((p.y - Cy[style]) / hh * .5f + .5f)) : 1));
        b.vert(p, norm(vec3{1, (p.y - Cy[style]) * 5, p.z * 3}), {0, 0});
      }
      for (int i = 0; i < n; i++) b.tri(c, c + 1 + i, c + 2 + i);
    }
    // arms
    const vec3 h = at(s, .55f, 1);
    const float t = thick ? .0020f : .0009f, ty = thick ? .0032f : .0012f;
    Ring g[] = {{h, {0, 0, t}, {0, ty, 0}, slot(C_LACE)}, {{h.x - .004f, .0125f, s * (fabsf(h.z) + .0045f)}, {0, 0, t}, {0, ty, 0}, slot(C_LACE)}, {{.040f, .0140f, s * .0740f}, {0, 0, t}, {0, ty, 0}, slot(C_LACE)},
                {{-.004f, .0140f, s * .0775f}, {0, 0, t}, {0, ty * .8f, 0}, slot(C_LACE)}, {{-.022f, -.002f, s * .0765f}, {t, 0, t}, {0, ty * .7f, 0}, slot(C_LACE)}};
    b.loft(g, 5, q == 2 ? 6 : 4, false);
    if (!thick && q == 2) {  // pads on the nose
      b.st = S(slot(C_TRIM, 1.2f));
      b.ball({.0885f, -.006f, s * .0112f}, {.0024f, .0042f, .0012f}, 6, 4);
    }
  }
  // bridge
  const vec3 i0 = at(-1, PI - .45f, 1), i1 = at(1, PI - .45f, 1);
  Ring g[4];
  for (int i = 0; i < 4; i++) {
    const float t = i / 3.f;
    g[i] = {lerp(i0, i1, t) + vec3{.0022f, .0022f, 0} * sinf(PI * t), {r, 0, 0}, {0, r * (thick ? 1.3f : 1), 0}, slot(C_TRIM)};
  }
  b.loft(g, 4, q == 2 ? 6 : 4, false);
  if (style == SP_AVIATOR) {
    const vec3 a0 = at(-1, PI - 1.1f, 1), a1 = at(1, PI - 1.1f, 1);
    b.st = S(slot(C_TRIM));
    b.cyl(a0, a1, r, r, 4, false);
  }
  return o;
}
static const Mesh &hatMesh(int type, int q) {
  static std::mutex made_;
  const std::lock_guard<std::mutex> one(made_);
  static Mesh M[9][3];
  Mesh &o = M[type][q];
  if (!o.v.empty()) return o;
  MB b(&o);
  const int nu = q == 2 ? 60 : q ? 30 : 12;
  auto rim = [](float th, float y, float t) {
    vec3 p = headP(th, std::min(y, .060f));
    return headOff({p.x, 0, p.z}, t) + vec3{0, y, 0};
  };
  // crown profile: rows of (height, offset from the skull, scale toward the crown, slot, shade)
  struct Row {
    float y, t, k;
    int c;
    float s;
  };
  auto crown = [&](auto &rows, float tilt, float back, float rib, bool seams = false, float sag = 0) {
    const Row *r = rows;
    const int n = (int)std::size(rows);
    seams = seams && q;
    sheet(
        o, nu, n - 1,
        [=](float u, float v) {
          float x = v * (n - 1);
          int i = std::min(n - 2, (int)x);
          float f = x - i;
          float th = u * TAU;
          if (seams) {  // six panels, the columns crowded along the seams between them
            const float s = u * 6, m = 2 * (s - floorf(s)) - 1;
            th = (floorf(s) + .5f + .5f * sgn(m) * powf(fabsf(m), .45f)) * TAU / 6;
          }
          float y = lerp(r[i].y, r[i + 1].y, f), t = lerp(r[i].t, r[i + 1].t, f), k = lerp(r[i].k, r[i + 1].k, f);
          const float m = fabsf(sinf(th * 3));
          t += rib * cosf(th * 30) * (k > .3f) + (seams && i > 0 ? .0005f * smooth(0, .5f, m) - .0012f * smooth(.10f, 0, m) : 0) + sag * wander(th * 3 + y * 40) * smooth(.06f, .12f, y);
          vec3 p = rim(th, y, t);
          return vec3{p.x * k - back * (1 - k), y + p.x * tilt * k, p.z * k};
        },
        [=](float u, float v, vec3) {
          const Row &w = r[std::min(n - 1, (int)(v * (n - 1) + .5f))];
          return slot(w.c, w.s * (seams && v > .2f && fabsf(u * 6 - floorf(u * 6 + .5f)) < .01f ? .74f : 1));
        });
  };
  if (type == 1) {
    static const Row r[] = {{.034f, .003f, 1, C_HAT, .5f},      {.030f, .0095f, 1, C_HAT, .84f},    {.044f, .0130f, 1, C_HAT, .96f},
                            {.064f, .0130f, 1, C_HAT, 1},       {.076f, .0095f, 1, C_HAT, .60f},     {.081f, .009f, 1, C_HAT, .9f},
                            {.100f, .0095f, .975f, C_HAT, 1},   {.120f, .0095f, .885f, C_HAT, 1.02f}, {.136f, .010f, .74f, C_HAT, 1.03f},
                            {.148f, .010f, .54f, C_HAT, 1.03f}, {.155f, .010f, .30f, C_HAT, 1.03f}, {.158f, .010f, 0, C_HAT, .9f}};
    crown(r, .24f, .034f, q == 2 ? .0014f : 0, false, .0016f);
  }
  if (type == 2) {
    static const Row r[] = {{.034f, .004f, 1, C_HAT, .5f},      {.034f, .0065f, 1, C_HAT, .9f},     {.048f, .0075f, 1, C_HAT, .97f}, {.076f, .0080f, 1, C_HAT, 1},
                            {.104f, .0080f, .925f, C_HAT, 1.02f}, {.127f, .0080f, .755f, C_HAT, 1.03f}, {.142f, .0080f, .52f, C_HAT, 1.03f},
                            {.150f, .0080f, .26f, C_HAT, 1.03f}, {.152f, .0080f, 0, C_HAT, 1.03f}};
    crown(r, .10f, 0, 0, true, .0007f);
    b.st = S(slot(C_HAT2));
    b.ball({0, .1535f, 0}, {.007f, .004f, .007f}, q ? 8 : 5, q ? 5 : 3);
    sheet(
        o, q == 2 ? 22 : q ? 14 : 6, q ? 7 : 3,
          [=](float u, float v) {
            // over the top, round the edge and back underneath
            const float a = (u - .5f) * 2.0f, s = sinf(a), w = v < .5f ? v * 2 : v < .7f ? 1 : (1 - v) / .3f, d = v < .5f ? 0 : v < .7f ? .0036f * (v - .5f) / .2f : .0036f;
            const vec3 p = rim(a, .040f, .0085f);
            const float e = sqrtf(std::max(.002f, 1 - powf(fabsf(a), 3.f))), out = .080f * w * e;
            return vec3{p.x + out, .0490f - d - .030f * s * s * (.30f + w * e) - .014f * w * w * e, p.z * (1 + .02f * w)};
          },
          [=](float, float v, vec3) { return slot(C_HAT2, v > .55f ? .55f : v > .4f ? .86f : 1); });
  }
  if (type == 3) {
    static const Row r[] = {{.028f, .056f, 1, C_HAT, .80f},     {.030f, .058f, 1, C_HAT, .95f}, {.046f, .034f, 1, C_HAT, .92f},
                            {.058f, .013f, 1, C_HAT, .75f},     {.090f, .013f, .98f, C_HAT, 1}, {.132f, .012f, .88f, C_HAT, 1.02f},
                            {.146f, .012f, .70f, C_HAT, 1.05f}, {.148f, .012f, 0, C_HAT, 1.05f}};
    crown(r, .04f, 0, 0);
  }
  if (type == 4) {
    static const Row r[] = {{.050f, .062f, 1, C_HAT, .7f},  {.053f, .066f, 1, C_HAT, 1},        {.046f, .036f, 1, C_HAT, .95f},
                            {.044f, .012f, 1, C_HAT2, .7f}, {.068f, .012f, 1, C_HAT2, 1},       {.072f, .013f, 1, C_HAT, .95f},
                            {.125f, .010f, .92f, C_HAT, 1}, {.160f, .006f, .76f, C_HAT, 1.03f}, {.150f, .002f, .30f, C_HAT, .85f},
                            {.146f, 0, 0, C_HAT, .8f}};
    crown(r, .05f, 0, 0);
  }
  if (type == 6) {
    static const Row r[] = {{.034f, .003f, 1, C_HAT2, .7f},     {.032f, .011f, 1, C_HAT2, 1},      {.066f, .013f, 1, C_HAT2, 1.2f},
                            {.068f, .013f, 1, C_HAT, .9f},      {.092f, .021f, 1, C_HAT, 1},       {.110f, .031f, 1, C_HAT, 1.05f},
                            {.120f, .030f, .96f, C_HAT, 1.05f}, {.128f, .020f, .70f, C_HAT, 1.0f}, {.126f, .010f, 0, C_HAT, 1}};
    crown(r, .16f, 0, 0);
    for (float d : {0.f, -.004f})
      sheet(
          o, q ? 14 : 6, q ? 4 : 2,
          [=](float u, float v) {
            float a = (u - .5f) * 1.9f;
            vec3 p = rim(a, .036f, .010f);
            float e = sinf(a), out = .058f * v * sqrtf(std::max(0.f, 1 - e * e * .75f));
            return vec3{p.x + out, .050f + d - .018f * e * e - .020f * v, p.z};
          },
          [=](float, float, vec3) { return slot(C_HAT2, d < 0 ? .6f : 1.6f); });
    if (q) {
      b.st = S(slot(C_TRIM));
      b.ball({.118f, .092f, 0}, {.006f, .017f, .014f}, 8, 6);
    }
  }
  if (type == 7) {
    static const Row r[] = {{.030f, .022f, 1, C_HAT, .7f},      {.032f, .029f, 1, C_HAT, .95f}, {.040f, .019f, 1, C_HAT, .92f},
                            {.070f, .019f, 1, C_HAT, 1},        {.103f, .019f, .945f, C_HAT, 1}, {.124f, .019f, .855f, C_HAT, 1.02f}, {.143f, .019f, .72f, C_HAT, 1.02f},
                            {.157f, .020f, .55f, C_HAT, 1.05f}, {.167f, .020f, .37f, C_HAT, 1.05f}, {.172f, .020f, .18f, C_HAT, 1.05f}, {.174f, .020f, 0, C_HAT, 1.05f}};
    crown(r, .06f, 0, 0);
    if (q) {
      b.st = S(slot(C_HAT, 1.06f));
      for (float z : {-.022f, 0.f, .022f}) {
        Ring g[7];
        for (int i = 0; i < 7; i++) {
          float a = lerp(.62f, 2.52f, i / 6.f);
          g[i] = {{.1165f * cosf(a) - .002f, .064f + .1115f * sinf(a), z}, {0, 0, .005f}, vec3{cosf(a), sinf(a), 0} * .005f, slot(C_HAT, 1.06f)};
        }
        b.loft(g, 7, 5);
      }
      sheet(
          o, 12, 2,
          [=](float u, float v) {
            float a = (u - .5f) * 1.7f;
            vec3 p = rim(a, .034f, .024f);
            return vec3{p.x + .034f * v * powf(cosf(a * 1.84f), .6f), .0385f - .004f * v, p.z};
          },
          [=](float, float, vec3) { return slot(C_HAT, .97f); });
    }
  }
  if (type == 8) {
    static const Row r[] = {{.030f, .004f, 1, C_HAT, .7f}, {.030f, .012f, 1, C_HAT, .95f}, {.085f, .014f, 1, C_HAT, .98f}, {.094f, .020f, 1, C_HAT, .85f},
                            {.135f, .040f, 1, C_HAT, 1},   {.175f, .042f, .98f, C_HAT, 1}, {.198f, .030f, .80f, C_HAT, 1}, {.205f, .010f, 0, C_HAT, .95f}};
    crown(r, .05f, .006f, q ? .004f : 0);
  }
  if (type == 5)  // u round the opening from below one ear to below the other, v back over the head to the nape
    sheet(
        o, q == 2 ? 36 : q ? 22 : 10, q == 2 ? 14 : q ? 9 : 5,
        [=](float u, float v) {
          const float f = (u - .5f) * 4.7f, c = cosf(f), s = sinf(f), low = smooth(.28f, .5f, fabsf(u - .5f)), top = 1 - low;
          const float k = v < .12f ? lerp(.955f, 1.f, sinf(v / .12f * PI / 2)) : v < .45f ? 1 + .035f * sinf((v - .12f) / .33f * PI * .5f) : 1.035f * sqrtf(std::max(0.f, 1 - powf((v - .45f) / .55f, 2.6f)));
          const float x = lerp(.082f + .012f * c - .030f * low, -.137f - .010f * hump(u - .5f, .16f), v), fold = wander(v * 13 + fabsf(f) * 2.2f) * smooth(.12f, .4f, v) * low;
          return vec3{x, .012f + c * (.136f - .010f * v * top) * k - low * (.082f - .030f * v) + .004f * fold, s * (.0925f - .012f * low) * k + s * .004f * fold};
        },
        [=](float u, float v, vec3) { return slot(C_HAT, (v < .02f ? .55f : v < .10f ? .92f : 1) * (fabsf(u - .5f) < .02f && v > .1f ? .82f : 1)); });
  return o;
}
// Left hand, wrist at the origin: x along the fingers, y off the back of the hand, z on the thumb side. Mirrored for the right.
static const Mesh &handMesh(int grip, int q) {
  static std::mutex made_;
  const std::lock_guard<std::mutex> one(made_);
  static Mesh M[2][3];
  Mesh &o = M[grip][q];
  if (!o.v.empty()) return o;
  MB b(&o);
  auto R = [](vec3 c, vec3 d, float w, float t, float s = 1) {
    vec3 n = norm(vec3{-d.y, d.x, 0});
    return Ring{c, {0, 0, w}, n * t, slot(C_SKIN, s)};
  };
  if (!q) {
    float a = grip ? 1.5f : .4f;
    Ring g[] = {R({-.015f, 0, 0}, {1, 0, 0}, .024f, .017f), R({.05f, 0, 0}, {1, 0, 0}, .040f, .016f), R({.09f, -.004f, 0}, {1, -a * .5f, 0}, .039f, .013f),
                R(vec3{.09f, -.004f, 0} + vec3{cosf(a), -sinf(a), 0} * .06f, {cosf(a), -sinf(a), 0}, .030f, .010f)};
    b.loft(g, 4, 7);
    metres(o, 0, .18f, .17f);
    return o;
  }
  Ring p[] = {R({-.018f, 0, 0}, {1, 0, 0}, .023f, .018f), R({.008f, 0, 0}, {1, 0, 0}, .026f, .017f), R({.038f, 0, .001f}, {1, 0, 0}, .037f, .0165f),
              R({.068f, .001f, 0}, {1, 0, 0}, .041f, .015f), R({.088f, 0, 0}, {1, 0, 0}, .0395f, .0115f, .94f)};
  b.loft(p, 5, 12, true, .8f);
  for (int i = 0; i < 4; i++) {
    static const float Ln[] = {.069f, .077f, .072f, .057f};
    float z = .0295f - .0197f * i, r = i == 3 ? .0083f : .0095f, A = 0;
    vec3 c{.079f, 0, z};
    Ring g[6];
    for (int k = 0; k < 6; k++) {
      float s0 = grip ? (k == 1 ? 1.0f : k == 3 ? 1.25f : k == 4 ? .5f : 0) : (k == 1 ? .22f + .06f * i : k == 3 ? .36f : k == 4 ? .2f : 0);
      A += s0;
      vec3 d{cosf(A), -sinf(A), (1.5f - i) * (grip ? -.02f : .05f)};
      g[k] = R(c, d, r * (k == 5 ? .5f : k == 4 ? .9f : 1), r * (k == 5 ? .5f : k == 4 ? .88f : 1.02f), k == 2 ? .94f : 1);
      c += d * (Ln[i] * (k == 0 ? .10f : k == 4 ? .14f : .25f));
    }
    b.loft(g, 6, 7);
  }
  {
    vec3 c{.012f, -.004f, .020f}, d = grip ? norm(vec3{.62f, -.62f, .48f}) : norm(vec3{.72f, -.30f, .62f});
    Ring g[5];
    for (int k = 0; k < 5; k++) {
      if (k == 2) d = grip ? norm(vec3{.72f, -.66f, -.25f}) : norm(vec3{.93f, -.25f, .26f});
      float r = k == 4 ? .005f : k == 0 ? .0135f : .0112f;
      vec3 n = norm(cross(d, vec3{0, 1, 0}));
      g[k] = {c, n * r, cross(n, d) * r * .95f, slot(C_SKIN)};
      c += d * (k == 3 ? .010f : .022f);
    }
    b.loft(g, 5, 7);
  }
  metres(o, 0, .12f, .10f);
  return o;
}
// Shoes: ankle at the origin, toe along +x, sole at y = -ANKLE.
static const Mesh &shoeMesh(int type, int q) {
  static std::mutex made_;
  const std::lock_guard<std::mutex> one(made_);
  static Mesh M[7][3];
  Mesh &o = M[type][q];
  if (!o.v.empty()) return o;
  bool dr = type == 1;
  int nu = q == 2 ? 26 : q ? 16 : 8, nv = q == 2 ? 22 : q ? 12 : 6;
  static const float TP[][2] = {{-.078f, -.030f}, {-.070f, .004f}, {-.05f, .020f},  {-.02f, .024f},  {.015f, .016f}, {.05f, -.010f},
                                {.09f, -.028f},   {.13f, -.034f},  {.165f, -.038f}, {.187f, -.050f}, {.198f, -.066f}},
                     WD[][2] = {{-.078f, .020f}, {-.068f, .034f}, {-.04f, .040f}, {.0f, .042f},  {.05f, .046f},
                                {.10f, .051f},   {.14f, .050f},   {.17f, .041f},  {.19f, .024f}, {.198f, .008f}};
  auto P = [=](float u, float v) {
    float x = lerp(-.078f, .198f, v), a = u * TAU, tp = curve(TP, 11, x), w = curve(WD, 10, x), c = cosf(a), s = sinf(a);
    if (dr) {
      w *= .84f;
      tp -= .012f * smooth(.02f, .1f, x);
      x *= 1.05f;
    }
    if (type == 3) { w *= .91f; tp -= .010f; }
    if (type == 4) tp += .078f * smooth(.067f, -.01f, x);
    if (type == 5) { tp += .011f * smooth(.12f, .01f, x); w *= .94f; }
    if (type == 6) { tp += .049f * smooth(.05f, .0f, x); w *= 1.06f; }
    if (type == 2) tp += .035f * smooth(.04f, .0f, x);
    float y = lerp(-.070f, tp, .5f + .5f * sgn(s) * powf(fabsf(s), s > 0 ? .75f : .5f));
    if (x < 0) x *= 1 - (type ? .46f : .12f) * smooth(-.05f, .015f, y);
    return vec3{x, y, sgn(c) * powf(fabsf(c), .72f) * w};
  };
  sheet(o, nu, nv, P, [=](float u, float, vec3 p) {
    float s = sinf(u * TAU);
    if (type == 3 && p.x > .132f) return slot(C_SOLE);
    if (type == 5 && fabsf(s) < .6f && fabsf(p.x-.09f+p.y*.8f)<.013f) return slot(C_TRIM);
    if (type == 0 || type >= 3) {
      if (s > .55f && p.x > .02f && p.x < .105f) return slot(C_LACE, .92f);
      float k = p.x - p.y * .9f;
      if (fabsf(s) < .55f && ((k > .055f && k < .080f) || (k > .098f && k < .118f))) return slot(C_TRIM);
      if (p.x > .135f) return slot(C_SHOE, 1.12f);
    }
    return slot(C_SHOE, p.x < -.04f ? .9f : 1);
  });
  float g = dr ? .0f : .005f, h0 = -ANKLE, h1 = dr ? -.068f : type == 3 ? -.061f : type == 6 ? -.045f : -.052f;
  sheet(
      o, nu, dr ? 3 : 4,
      [=](float u, float v) {
        float a = u * TAU, c = cosf(a), s = sinf(a), x = .060f + sgn(c) * powf(fabsf(c), .92f) * (c > 0 ? .145f + g : .142f + g),
              w = (curve(WD, 10, clampf(x, -.066f, .180f)) * (dr ? .84f : 1.f) + g) * powf(fabsf(s), .62f);
        if (dr) x *= 1.05f;
        float k = v < .2f ? v * 5 : v > .8f ? 1 - (v - .8f) * 5 * .5f : 1;
        k = lerp(v < .5f ? 0.f : .8f, 1.f, k);
        return vec3{lerp(.06f, x, k), v < .2f ? h0 : v > .8f ? h1 : lerp(h0, h1, (v - .2f) / .6f), sgn(s) * w * k};
      },
      [=](float, float v, vec3) {
        return slot(C_SOLE, v < .2f ? .5f : v > .45f && v < .6f && !dr ? .8f : 1);
      });
  MB b(&o);
  if (type == 4 || type == 6) {
    b.st = S(slot(C_TRIM));
    float y = type == 4 ? .079f : .048f;
    b.cyl({-.012f,y-.024f,0},{-.012f,y,0},.054f,.050f,16);
  }
  if ((type == 0 || type >= 3) && q) {
    b.st = S(slot(C_SHOE, 1.1f));
    b.ball({.012f, .022f, 0}, {.022f, .026f, .030f}, 10, 7);
    if (q == 2)
      for (int i = 0; i < 4; i++) {
        float x = .036f + .018f * i;
        b.st = S(slot(C_WHITE));
        b.X = mTrans({x, curve(TP, 11, x) + .001f, 0}) * mQuat(qaxis({0, 0, 1}, -.42f));
        b.roundBox({0, 0, 0}, {.0042f, .0032f, .021f}, .002f);
        b.X = mat4();
      }
  }
  return o;
}

// ---- folds ----
// Cloth is never as smooth as the body under it. Folds is a map of how far a garment stands off that shape, laid out flat: rows along it in metres, columns
// round it in turns (0 the right side of the body, .25 the front). Each is drawn once, from a short list of creases and in a few versions; everybody wears
// one version of each for good, and on his left limbs the mirror image of another. Nothing in them depends on the pose, so they stay where they are.
struct Crease {
  float y0, u0, y1, u1, w, h;
};  // a rounded ridge from one point to another, half its width and its height in metres, with a hollow along either side
enum FoldKind { FO_LEG, FO_SLEEVE, FO_BODY, FO_CROOK, FO_LAP, FO_N };
struct Folds {
  static constexpr int R = 56, C = 32;
  float y0 = 0, y1 = 0, h[R + 1][C];
};
static const Folds &foldsOf(int kind, uint32_t version) {
  static std::mutex made_;
  const std::lock_guard<std::mutex> one(made_);
  static Folds M[FO_N][4];
  Folds &o = M[kind][version & 3];
  if (o.y1 > 0) return o;
  // The right limb, where 0 is its outer side and .5 the inner one. What gathers most: crotch and seat, the back of the knee, the cloth that rests on the shoe.
  static const Crease leg[] = {{.05f, .47f, .02f, .16f, .017f, .0060f}, {.08f, .48f, .11f, .15f, .018f, .0055f}, {.12f, .46f, .21f, .20f, .019f, .0040f},
                              {.07f, .53f, .15f, .86f, .020f, .0055f}, {.12f, .55f, .23f, .92f, .021f, .0045f}, {.17f, .04f, .40f, .30f, .024f, .0040f},
                              {.24f, .97f, .46f, .72f, .024f, .0035f}, {.395f, .58f, .405f, .93f, .015f, .0060f}, {.435f, .92f, .455f, .58f, .016f, .0060f},
                              {.355f, .62f, .345f, .90f, .016f, .0045f}, {.47f, .10f, .53f, .42f, .019f, .0035f}, {.49f, .68f, .67f, .34f, .021f, .0050f},
                              {.53f, .84f, .72f, 1.15f, .021f, .0050f}, {.62f, .60f, .69f, .90f, .018f, .0045f}, {.715f, .02f, .745f, .40f, .016f, .0070f},
                              {.750f, .48f, .715f, .92f, .016f, .0065f}, {.775f, .12f, .795f, .52f, .014f, .0065f}, {.795f, .58f, .770f, 1.02f, .014f, .0060f}},
      // From the armpit round the shoulder, the hollow of the elbow, and the slack that slides down to the cuff.
      sleeve[] = {{.070f, .43f, .020f, .18f, .013f, .0045f}, {.070f, .57f, .020f, .84f, .013f, .0045f}, {.105f, .10f, .200f, .38f, .015f, .0045f},
                  {.120f, .95f, .220f, .68f, .015f, .0040f}, {.160f, .30f, .210f, .58f, .014f, .0035f}, {.245f, .08f, .262f, .44f, .012f, .0050f},
                  {.292f, .45f, .305f, .08f, .012f, .0045f}, {.235f, .60f, .250f, .90f, .013f, .0030f}, {.330f, .05f, .365f, .46f, .013f, .0050f},
                  {.395f, .54f, .370f, .96f, .013f, .0050f}, {.420f, .98f, .450f, 1.42f, .012f, .0055f}, {.462f, .46f, .440f, .92f, .012f, .0055f},
                  {.488f, .00f, .496f, .46f, .011f, .0050f}},
      // Pulled from the armpits to the chest and the shoulder blades, slack at the waist, hanging loose below it; the last ones are the flutes of a coat or skirt.
      body[] = {{.405f, .055f, .26f, .175f, .020f, .0060f}, {.405f, .445f, .27f, .330f, .020f, .0060f}, {.360f, .040f, .20f, .120f, .020f, .0045f},
                {.360f, .460f, .19f, .375f, .020f, .0045f}, {.405f, .940f, .27f, .830f, .022f, .0060f}, {.405f, .560f, .26f, .670f, .022f, .0060f},
                {.300f, .205f, .02f, .180f, .026f, .0045f}, {.270f, .305f, -.02f, .335f, .026f, .0045f}, {.160f, .930f, .13f, 1.10f, .017f, .0065f},
                {.110f, .900f, .085f, 1.07f, .017f, .0065f}, {.150f, .420f, .12f, .580f, .017f, .0065f}, {.095f, .430f, .080f, .610f, .017f, .0065f},
                {.055f, .950f, .030f, 1.12f, .017f, .0050f}, {.120f, .650f, .105f, .850f, .019f, .0060f}, {.070f, .640f, .080f, .820f, .019f, .0050f},
                {.340f, .690f, .16f, .715f, .024f, .0045f}, {.340f, .810f, .15f, .790f, .024f, .0045f}, {.020f, .080f, -.12f, .100f, .022f, .0055f},
                {.010f, .400f, -.12f, .420f, .022f, .0055f}, {.000f, .620f, -.13f, .600f, .022f, .0050f}, {.000f, .880f, -.13f, .900f, .022f, .0050f},
                {-.10f, .03f, -.60f, .02f, .034f, .0100f}, {-.16f, .16f, -.60f, .14f, .030f, .0070f}, {-.14f, .34f, -.60f, .37f, .030f, .0070f},
                {-.10f, .48f, -.60f, .50f, .034f, .0100f}, {-.12f, .63f, -.60f, .62f, .032f, .0090f}, {-.18f, .75f, -.60f, .76f, .028f, .0080f},
                {-.12f, .87f, -.60f, .89f, .032f, .0090f}},
      // The hollow of a bent elbow or knee: rows count from the joint, columns from the inside of the bend. Folds fan out from the hollow and die on the outside.
      crook[] = {{.018f, .00f, .052f, .30f, .0105f, .0100f}, {.018f, .00f, .050f, -.30f, .0105f, .0100f}, {-.018f, .00f, -.050f, .30f, .0105f, .0100f},
                 {-.018f, .00f, -.052f, -.30f, .0105f, .0100f}, {.050f, -.10f, .100f, .24f, .0130f, .0070f}, {-.052f, .10f, -.105f, -.24f, .0130f, .0070f},
                 {.000f, .14f, .002f, .36f, .0110f, .0060f}, {.000f, -.14f, -.002f, -.36f, .0110f, .0060f}, {.085f, .06f, .125f, -.20f, .0130f, .0045f},
                 {-.085f, -.04f, -.125f, .22f, .0130f, .0045f}},
      // The front of a top when its wearer sits or bends.
      lap[] = {{-.035f, .06f, -.045f, .44f, .016f, .0085f}, {.015f, .46f, .005f, .10f, .017f, .0100f}, {.062f, .04f, .070f, .40f, .017f, .0085f},
               {.110f, .47f, .125f, .14f, .018f, .0060f}, {.175f, .08f, .165f, .38f, .019f, .0040f}};
  struct Map {
    float y0, y1, round, broad, high;  // the last two: no crease may be narrower than the mesh can show
    const Crease *c;
    size_t n;
  };
  static const Map T[] = {{0, .85f, .54f, 1.45f, 1.9f, leg, std::size(leg)}, {0, .55f, .33f, 1.40f, 1.6f, sleeve, std::size(sleeve)}, {-.56f, .56f, .98f, 1.60f, 2.f, body, std::size(body)},
                          {-.15f, .15f, .33f, 1.25f, 1.3f, crook, std::size(crook)}, {-.14f, .24f, .98f, 1.35f, 1.5f, lap, std::size(lap)}};
  const Map &t = T[kind];
  Rng r(kind * 97 + (version & 3) * 13 + 5);
  for (auto &row : o.h) std::fill(std::begin(row), std::end(row), 0.f);
  for (size_t n = 0; n < t.n; n++) {
    Crease c = t.c[n];
    const float j = kind == FO_CROOK ? .35f : 1;
    c.y0 += r.r(-.014f, .014f) * j, c.y1 += r.r(-.020f, .020f) * j, c.u0 += r.r(-.030f, .030f) * j, c.u1 += r.r(-.045f, .045f) * j;
    c.h *= r.r(.60f, 1.40f) * t.high, c.w *= r.r(.85f, 1.20f) * t.broad;
    vec2 d{(c.u1 - c.u0) * t.round, c.y1 - c.y0};
    const float L = len(d), bow = r.r(-1.2f, 1.2f) * c.w;
    d = d * (1 / L);
    for (int a = 0; a <= Folds::R; a++)
      for (int b = 0; b < Folds::C; b++)
        for (int turn = -1; turn < 2; turn++) {
          const float x = ((float)b / Folds::C + turn - c.u0) * t.round, y = lerp(t.y0, t.y1, (float)a / Folds::R) - c.y0, s = (x * d.x + y * d.y) / L;
          if (s < -.15f || s > 1.15f) continue;
          const float e = (x * d.y - y * d.x - bow * 4 * s * (1 - s)) / c.w;
          if (fabsf(e) < 4) o.h[a][b] += c.h * smooth(-.15f, .28f, s) * smooth(1.15f, .72f, s) * (hump(e, 1) - .5f * (hump(e - 1.7f, .9f) + hump(e + 1.7f, .9f)));
        }
  }
  o.y0 = t.y0;
  o.y1 = t.y1;
  return o;
}

// ---- skinning ----
struct Sec {
  vec3 c, a, b;
  float f = 1, k = 1;
  vec3 col;
  Mat mat = M_CLOTH;
  float sq = 0, v = -9, fold = .25f;
};             // cross-section: a = half width, b = half depth, f and k scale the front and back halves, sq squares off the front
               // v: metres along the cloth at rest, so that the weave stays put while the body moves (-9: measured); fold: see enum Fabric
static vec3 turned(vec3 s, vec3 from, vec3 to) { return s - (from + to) * (dot(s, to) / std::max(.02f, 1 + dot(from, to))); }  // carries s, square to from, along the shortest way
static const vec2 *circleOf(int seg);
// The tube of a small figure: no folds, no caps to speak of, and light as on a plain cylinder. One material each, a colour for every ring.
static void hoops(MB &m, const Sec *s, int n, int seg, const Finish &f, float fat = 1, bool c0 = false, bool c1 = false) {
  const vec2 *t = circleOf(seg);
  auto &o = *m.out;
  const uint32_t b = (uint32_t)o.v.size();
  Vtx x{{}, {}, {}, {0, 0, 0, 255}, {f.mat, MB::b8(f.rough), 0, MB::b8(f.param)}};
  const float round = TAU * sqrtf(dot(s[n / 2].a, s[n / 2].a)) / seg;
  for (int j = 0; j < n; j++) {
    const Sec &e = s[j];
    const vec3 na = e.a * (1 / dot(e.a, e.a)), nb = e.b * (1 / dot(e.b, e.b));
    x.c[0] = MB::b8(e.col.x), x.c[1] = MB::b8(e.col.y), x.c[2] = MB::b8(e.col.z);
    for (int i = 0; i <= seg; i++) {
      const float d = t[i].y > 0 ? e.f : e.k;
      x.p = e.c + e.a * (t[i].x * fat) + e.b * (t[i].y * d * fat);
      x.n = norm(na * t[i].x + nb * (t[i].y / d));
      x.uv = {round * i, e.v > -8 ? e.v : j * .1f};
      o.v.push_back(x);
    }
  }
  const int w = seg + 1;
  for (int j = 0; j + 1 < n; j++)
    for (int i = 0; i < seg; i++) {
      const uint32_t k = b + j * w + i, q[] = {k, k + w, k + w + 1, k, k + w + 1, k + 1};
      o.i.insert(o.i.end(), q, q + 6);
    }
  for (int e = 0; e < 2; e++)
    if (e ? c1 : c0) {
      const uint32_t k = b + e * (n - 1) * w, c = (uint32_t)o.v.size();
      x.n = norm(s[e ? n - 1 : 0].c - s[e ? n - 2 : 1].c);
      for (int i = 0; i < seg; i++) x.p = o.v[k + i].p, o.v.push_back(x);
      for (int i = 1; i + 1 < seg; i++) m.tri(c, c + i, c + i + 1);
    }
}
static constexpr int N_SEG[] = {8, 6};  // round the trunk at levels 2 and 3
struct Skin {  // lofted cloth and limbs, plus trim laid on the last tube
  static constexpr int ROWS = 34, COLS = 33;
  MB *mb = nullptr;
  int n = 0, sg = 0, lap = 0, ease = 0;  // ease: up to which row of a tube a kink at the hip is smoothed into one curve
  vec3 P[ROWS * COLS], N[ROWS * COLS], la[2], ld[2];
  float H[ROWS * COLS];                                     // how far folds have moved each point: hollows are darker, and the shader creases what is bunched up
  bool hung = false;                                        // whether H counts
  float V[ROWS], fold[ROWS], per[ROWS], around = 0, round = 0;  // of the last tube: metres along and bunching per row, 1 / radius, metres round it (set around first where the middle row changes)
  uint8_t fab = 0;                                          // what the cloth laid next is made of: enum Fabric
  float lr = 0, ll = 0;  // the first lap rows of a tube are kept off the thighs: start, direction, radius and length of each
  static const vec2 *circle(int seg, bool box) {
    static const struct Table {
      vec2 t[2][33][33];
      Table() : t{} {
        for (int b = 0; b < 2; b++)
          for (int n = 1; n <= 32; n++)
            for (int i = 0; i <= n; i++) {
              float a = TAU * (i % n) / n, c = cosf(a), s = sinf(a), p = b ? .58f : 1;
              t[b][n][i] = {sgn(c) * powf(fabsf(c), p) + 1e-6f, sgn(s) * powf(fabsf(s), p)};
            }
      }
    } T;
    return T.t[box][seg];
  }
  Vtx vtx(vec3 p, vec3 nn, vec2 uv, vec3 c, Mat mt, float fo) const {
    return {p, nn, uv, {MB::b8(c.x), MB::b8(c.y), MB::b8(c.z), 255},
            {mt, mt == M_SKIN ? (uint8_t)128 : mt == M_SIGN ? (uint8_t)235 : MB::b8(fo), 0, mt == M_SKIN ? (uint8_t)F_PERSON : mt == M_SIGN ? (uint8_t)0 : fab}};
  }
  uint32_t put(vec3 p, vec3 nn, vec2 uv, vec3 c, Mat mt, float fo = .25f) {
    mb->out->v.push_back(vtx(p, nn, uv, c, mt, fo));
    return (uint32_t)mb->out->v.size() - 1;
  }
  static float hollow(float h) { return clampf(h < 0 ? 1 + h * 20 : 1 + h * 7, .66f, 1.08f); }
  void tube(const Sec *s, int n_, int seg, int c0 = 1, int c1 = 1) {  // caps: 0 open, 1 flat, 2 hollow and dark like a sleeve end, 3 the same for a wide hem that one looks into, lit up so it stays cloth
    shape(s, n_, seg);
    finish(s, c0, c1);
  }
  void shape(const Sec *s, int n_, int seg) {  // first half of a tube: where it runs. hang and whatever else moves its points comes before finish
    n = n_;
    sg = seg;
    hung = false;
    const vec2 *t = circle(seg, false), *t2 = circle(seg, true);
    const int w = seg + 1;
    for (int j = 0; j < n; j++) {
      V[j] = s[j].v > -8 ? s[j].v : j ? V[j - 1] + len(s[j].c - s[j - 1].c) : 0;
      fold[j] = s[j].fold;
    }
    const Sec &mid = s[n / 2];
    const float deep = len(mid.b) * (mid.f + mid.k) * .5f;
    round = around > 0 ? around : TAU * sqrtf((dot(mid.a, mid.a) + deep * deep) * .5f);
    around = 0;
    for (int j = 0; j < n; j++) {
      const Sec &e = s[j];
      vec3 *p = P + j * w;
      for (int i = 0; i < seg; i++) {
        const float q = t[i].y > 0 ? e.sq : 0, x = lerp(t[i].x, t2[i].x, q), y = lerp(t[i].y, t2[i].y, q);
        p[i] = e.c + e.a * x + e.b * (y * (y > 0 ? e.f : e.k));
      }
      p[seg] = p[0];
    }
  }
  void loosen() {  // the first who moves points clears the record of it
    if (!hung) std::fill(H, H + n * (sg + 1), 0.f);
    hung = true;
  }
  void hang(const Folds &f, const Sec *s, const float *amp, bool mirror = false) {  // lets the tube hang in folds, scaled row by row
    int c0[COLS], c1[COLS];
    float cf[COLS];
    const int w = sg + 1;
    for (int i = 0; i <= sg; i++) {
      const float x = (float)(i % sg) / sg * Folds::C, y = mirror ? Folds::C * 1.5f - x : x;
      const int k = (int)y;
      c0[i] = k % Folds::C, c1[i] = (k + 1) % Folds::C, cf[i] = y - k;
    }
    loosen();
    for (int j = 0; j < n; j++) {
      const float y = clampf((V[j] - f.y0) / (f.y1 - f.y0), 0, 1) * Folds::R, a = amp[j];
      if (a == 0) continue;
      const int k = std::min((int)y, Folds::R - 1);
      const float g = y - k, q = 1 / sqrtf(std::max(1e-6f, (dot(s[j].a, s[j].a) + dot(s[j].b, s[j].b)) * .5f));
      const float *A = f.h[k], *B = f.h[k + 1];
      for (int i = 0; i <= sg; i++) {
        const float h = a * lerp(lerp(A[c0[i]], A[c1[i]], cf[i]), lerp(B[c0[i]], B[c1[i]], cf[i]), g);
        H[j * w + i] += h;
        P[j * w + i] += (P[j * w + i] - s[j].c) * (h * q);
      }
    }
  }
  void finish(const Sec *s, int c0, int c1) {
    const int seg = sg, w = seg + 1;
    // Pushes cloth out through the thighs. What hangs in front ends up on top of a raised thigh, what hangs behind under it; a column that only grazes one goes part of the way, so that no point ever jumps.
    const vec2 *t = circle(seg, false);
    const auto clear = [&](float r) {
      for (int j = 0; j < lap; j++) {
        const Sec &c = s[j];
        const vec3 down = norm(cross(c.b, c.a));
        const float deep = len(c.b);
        for (int i = 0; i <= seg; i++) {
          vec3 &p = P[j * w + i];
          const vec3 o = norm(c.a * t[i].x + c.b * t[i].y);
          for (int q = 0; q < 2; q++) {
            const vec3 out = norm(turned(o, down, ld[q])), d = p - la[q];
            const float along = dot(d, ld[q]), front = dot(o, c.b), past = along - clampf(along, front > 0 ? -.10f * front / deep : 0, ll);
            const vec3 x = d - ld[q] * along;
            const float e = dot(x, out), half2 = r * r - past * past - dot(x, x) + e * e;
            if (half2 <= 0) continue;
            const float half = sqrtf(half2);
            if (half > e) p += out * ((half - e) * smooth(0, .8f * r, half) * smooth(front > 0 ? r * 2 : r * .6f, 0, -e - half));
          }
        }
      }
    };
    clear(lr);
    if (ease) {
      for (int e = 0; e < 3; e++)
        for (int k = w * 2; k < ease * w; k++) P[k] = lerp(P[k], (P[k - w] + P[k + w]) * .5f, .6f);
      clear(lr - .012f);
    }
    auto &out = *mb->out;
    const uint32_t base = (uint32_t)out.v.size();
    out.v.resize(base + n * w);
    Vtx *v = &out.v[base];
    for (int j = 0; j < n; j++) {
      const vec3 *p = P + j * w, *up = P + std::min(j + 1, n - 1) * w, *dn = P + std::max(j - 1, 0) * w;
      const Sec &e = s[j];
      Vtx x = vtx({}, {}, {0, V[j]}, e.col, e.mat, e.fold);
      for (int i = 0; i <= seg; i++) {
        vec3 nn = cross(p[i == seg ? 1 : i + 1] - p[i ? i - 1 : seg - 1], up[i] - dn[i]), rad = p[i] - e.c;
        if (dot(nn, nn) < 1e-16f) nn = rad;
        if (dot(nn, rad) < 0) nn = -nn;
        N[j * w + i] = x.n = norm(nn);
        x.p = p[i];
        x.uv.x = round * i / seg;
        if (hung) {
          const float h = H[j * w + i], q = hollow(h);
          x.c[0] = MB::b8(e.col.x * q), x.c[1] = MB::b8(e.col.y * q), x.c[2] = MB::b8(e.col.z * q);
          x.m[1] = MB::b8(e.fold + std::min(.45f, fabsf(h) * 26));
        }
        *v++ = x;
      }
    }
    size_t at_ = out.i.size();
    out.i.resize(at_ + (n - 1) * seg * 6);
    uint32_t *ix = &out.i[at_];
    for (int j = 0; j + 1 < n; j++)
      for (int i = 0; i < seg; i++) {
        const uint32_t k = base + j * w + i;
        for (uint32_t q : {k, k + w, k + w + 1, k, k + w + 1, k + 1}) *ix++ = q;
      }
    for (int e = 0; e < 2; e++)
      if (int c = e ? c1 : c0) {
        int j = e ? n - 1 : 0;
        vec3 nn = norm(s[j].c - s[e ? n - 2 : 1].c), col = c > 1 ? s[j].col * (c == 3 ? 1.4f : .34f) : s[j].col;
        uint32_t k = put(s[j].c - nn * (c > 1 ? .03f : -.004f), nn, {0, 0}, col, s[j].mat);
        for (int i = 0; i <= seg; i++) put(P[j * w + i], nn, {0, 0}, col, s[j].mat);
        for (int i = 0; i < seg; i++) mb->tri(k, k + 1 + i, k + 2 + i);
      }
  }
  float row(float v) const {  // the row, with its fraction, where the last tube is v metres along
    int j = 0;
    while (j < n - 2 && V[j + 1] < v) j++;
    return j + clampf((v - V[j]) / std::max(1e-5f, V[j + 1] - V[j]), 0, 1);
  }
  vec3 at(float j, float u, vec3 &nn) const {
    float x = (u - floorf(u)) * sg;
    const int a = std::min(n - 2, (int)j), i = std::min(sg - 1, (int)x), k = a * (sg + 1) + i, l = k + sg + 1;
    x -= i, j -= a;
    nn = norm(lerp(lerp(N[k], N[k + 1], x), lerp(N[l], N[l + 1], x), j));
    return j > x ? P[k] + (P[l] - P[k]) * j + (P[l + 1] - P[l]) * x : P[k] + (P[k + 1] - P[k]) * x + (P[l + 1] - P[k + 1]) * j;  // exactly on the triangles that finish makes
  }
  void ribbon(int j0, int j1, float u0, float u1, float w0, float w1, vec3 col, float lift = .004f,
              Mat mt = M_CLOTH) {  // strip along the tube; u 0 right, .25 front, .5 left, .75 back
    uint32_t b = 0;
    for (int j = j0; j <= j1; j++) {
      float t = (float)(j - j0) / std::max(1, j1 - j0), u = lerp(u0, u1, t);
      vec3 nn, x, p = at(j, u, nn), q = at(std::min(j + 1, n - 1), u, x) - at(std::max(j - 1, 0), u, x), sd = norm(cross(nn, q)) * lerp(w0, w1, t);
      const float hw = lerp(w0, w1, t);
      uint32_t k = put(p + sd + nn * lift, nn, {.1f + hw, V[j]}, col, mt, fold[j] * .5f);
      put(p - sd + nn * lift, nn, {.1f - hw, V[j]}, col, mt, fold[j] * .5f);
      if (j == j0) b = k;
    }
    for (int j = 0; j < j1 - j0; j++) {
      uint32_t k = b + j * 2;
      mb->tri(k, k + 1, k + 3);
      mb->tri(k, k + 3, k + 2);
    }
  }
  // A sheet of (ny + 1) rows of (nx + 1) points. Its normals point away from `in`; size: its extent in metres, for the weave, or where each point lies in the weave of the tube.
  void grid(const vec3 *p, const float *shade, int ny, int nx, vec3 in, vec2 size, vec3 col, float fo = .15f, const vec2 *weave = nullptr) {
    const uint32_t b = (uint32_t)mb->out->v.size();
    const int w = nx + 1;
    for (int j = 0; j <= ny; j++)
      for (int i = 0; i <= nx; i++) {
        const int k = j * w + i;
        vec3 nn = norm(cross(p[k + (i < nx)] - p[k - (i > 0)], p[k + (j < ny) * w] - p[k - (j > 0) * w]));
        if (dot(nn, p[k] - in) < 0) nn = -nn;
        put(p[k], nn, weave ? weave[k] : vec2{size.x * i / nx, size.y * j / ny}, col * shade[k], M_CLOTH, fo);
      }
    for (int j = 0; j < ny; j++)
      for (int i = 0; i < nx; i++) {
        const uint32_t k = b + j * w + i;
        mb->tri(k, k + w, k + w + 1);
        mb->tri(k, k + w + 1, k + 1);
      }
  }
  // Edges that end on the cloth go a little under it: they must not run along in its plane.
  // A piece sewn onto the last tube, which moves and folds with it. f(y, x), both from 0 to 1, returns metres along, turns round, height above the cloth, shade.
  template <class F> void sew(int ny, int nx, vec3 col, const F &f, float fo = .1f) {
    static thread_local vec3 p[560];  // static, here and elsewhere: clearing it for every button would take longer than sewing the button on
    static thread_local float sh[560];
    static thread_local vec2 weave[560];
    vec3 in{0, 0, 0}, nn;
    for (int j = 0, k = 0; j <= ny; j++)
      for (int i = 0; i <= nx; i++, k++) {
        const vec4 q = f((float)j / ny, (float)i / nx);
        p[k] = at(row(q.x), q.y, nn);
        in += (p[k] - nn * .2f) * (1.f / ((ny + 1) * (nx + 1)));
        p[k] += nn * q.z;
        sh[k] = q.w;
        weave[k] = {q.y * round, q.x};
      }
    grid(p, sh, ny, nx, in, {}, col, fo, weave);
  }
  // The same as a long strip from height v0 to v1, with a row wherever the tube has one, so that it cannot sink into the cloth: f(v, x).
  template <class F> void strip(float v0, float v1, int nx, vec3 col, const F &f, float fo = .1f) {
    float y[ROWS + 2];
    int k = 0;
    y[k++] = v0;
    for (int j = 0; j < n; j++)
      if (V[j] > v0 + .006f && V[j] < v1 - .006f) y[k++] = V[j];
    y[k++] = v1;
    sew(k - 1, nx, col, [&](float a, float x) { return f(y[(int)(a * (k - 1) + .5f)], x); }, fo);
  }
  void flap(float v0, float v1, float u0, float u1, float lift, vec3 col, float slant = 0, float open = .7f) {  // pocket flap or patch: thick at the edges, dark under them
    sew(3, 5, col, [=](float y, float x) {
      static const float A[] = {0, .06f, .34f, .66f, .94f, 1};
      const bool e = x < .1f || x > .9f || y < .1f || y > .9f;
      const float a = A[(int)(x * 5 + .5f)], b = y < .1f ? 0.f : y < .5f ? .10f : y < .9f ? .92f : 1.f;
      return vec4{lerp(v0, v1, b) + slant * (a - .5f), lerp(u0, u1, a), e ? -.002f : lift, e ? open : 1.f};
    });
  }
  // A strap along a path on the last tube, given as heights and turns; mirror: over the other shoulder.
  void strap(const vec2 *q, int k, float hw, vec3 col, bool mirror, float lift = .010f) {
    static thread_local vec3 p[100], c[33], nn[33];
    static thread_local float sh[100];
    vec3 in{0, 0, 0};
    const int m = (k - 1) * 2;
    for (int j = 0; j <= m; j++) {
      const vec2 a = q[std::max(0, (j - 1) / 2)], b = q[j / 2], d = q[std::min(k - 1, j / 2 + 1)], e = q[std::min(k - 1, j / 2 + 2)];
      const vec2 x = j & 1 ? (b + d) * .5625f - (a + e) * .0625f : b;
      c[j] = at(row(x.x), mirror ? .5f - x.y : x.y, nn[j]);
      in += c[j] * (1.f / (m + 1));
    }
    for (int j = 0; j <= m; j++) {
      const vec3 s = norm(cross(nn[j], c[std::min(m, j + 1)] - c[std::max(0, j - 1)])) * hw;
      for (int i = 0; i < 3; i++) {
        p[j * 3 + i] = c[j] + s * (float)(i - 1) + nn[j] * (i == 1 ? lift + .003f : lift);
        sh[j * 3 + i] = i == 1 ? 1.f : .66f;
      }
    }
    grid(p, sh, m, 2, in, {2 * hw, .05f * m}, col, 0);
  }
  void stud(float v, float u, float r, vec3 col, float lift = .006f) {  // button
    vec3 nn, p = at(row(v), u, nn), x = norm(cross(nn, vec3{.31f, .9f, .27f})), y = cross(nn, x);
    const uint32_t k = put(p + nn * (lift + .002f), nn, {0, 0}, col, M_CLOTH, 0);
    for (int i = 0; i < 6; i++) put(p + nn * lift + x * (r * cosf(i * TAU / 6)) + y * (r * sinf(i * TAU / 6)), norm(nn + x * (.5f * cosf(i * TAU / 6)) + y * (.5f * sinf(i * TAU / 6))), {0, 0}, col * .8f, M_CLOTH, 0);
    for (int i = 0; i < 6; i++) mb->tri(k, k + 1 + i, k + 1 + (i + 1) % 6);
  }
  void apron(float top, const Sec *low, int nl, vec3 col) {  // bib laid on the shirt from the height top down, then over the lap along the sections low
    const int K = 8, S_ = 7, m = S_ + 1 + nl;
    vec3 q[12][K + 1];
    float along[12];
    for (int j = 0; j < m; j++) along[j] = j <= S_ ? lerp(top, V[0], (float)j / S_) : low[j - S_ - 1].v;
    for (int j = 0; j < m; j++)
      for (int i = 0; i <= K; i++) {
        float x = 2.f * i / K - 1;
        if (j <= S_) {
          vec3 nn;
          q[j][i] = at(row(along[j]), .25f - x * lerp(.075f, .20f, smooth(0, .55f, (float)j / S_)), nn);
          q[j][i] += nn * (.012f + (j == S_) * .016f);
        } else {
          const Sec &c = low[j - S_ - 1];
          float a = x * 1.2f;
          q[j][i] = c.c + c.a * sinf(a) + c.b * (c.f * cosf(a));
        }
      }
    uint32_t b = (uint32_t)mb->out->v.size();
    for (int j = 0; j < m; j++)
      for (int i = 0; i <= K; i++)
        put(q[j][i], norm(cross(q[j][std::min(i + 1, K)] - q[j][std::max(i - 1, 0)], q[std::max(j - 1, 0)][i] - q[std::min(j + 1, m - 1)][i])),
            {.5f * i / K, along[j]}, col, M_CLOTH, .2f);
    for (int j = 0; j + 1 < m; j++)
      for (int i = 0; i < K; i++) {
        uint32_t k = b + j * (K + 1) + i;
        mb->tri(k, k + K + 1, k + K + 2);
        mb->tri(k, k + K + 2, k + 1);
      }
  }
  void print(float v0, float v1, float u0, float u1, vec4 uv) {  // picture from the sign atlas wrapped onto the cloth
    const int K = 10, M = 6;
    const uint32_t b = (uint32_t)mb->out->v.size();
    for (int j = 0; j <= M; j++) {
      const float y = (float)j / M, r = row(lerp(v0, v1, y));
      for (int i = 0; i <= K; i++) {
        vec3 nn, p = at(r, lerp(u0, u1, (float)i / K), nn);
        put(p + nn * .004f, nn, {lerp(uv.x, uv.z, (float)i / K), lerp(uv.y, uv.w, y)}, {.74f, .74f, .74f}, M_SIGN);
      }
    }
    for (int j = 0; j < M; j++)
      for (int i = 0; i < K; i++) {
        uint32_t k = b + j * (K + 1) + i;
        mb->tri(k, k + 1, k + K + 2);
        mb->tri(k, k + K + 2, k + K + 1);
      }
  }
};
static const vec2 *circleOf(int seg) { return Skin::circle(seg, false); }
static constexpr float ROUNDED = .30f;                         // of either bone, where a limb bends in a curve
static vec3 limbAt(vec3 a, vec3 k, vec3 c, float t, vec3 &d) {  // t 0..1 along the first bone, 1..2 along the second, rounded at the joint
  const float w = ROUNDED;
  if (t < 1 - w) {
    d = norm(k - a);
    return lerp(a, k, t);
  }
  if (t > 1 + w) {
    d = norm(c - k);
    return lerp(k, c, t - 1);
  }
  vec3 k0 = lerp(a, k, 1 - w), k1 = lerp(k, c, w);
  float q = (t - 1 + w) / (2 * w);
  d = norm(lerp(k - k0, k1 - k, q));
  return lerp(lerp(k0, k, q), lerp(k, k1, q), q);
}
struct LSec {
  float t, r, f, k;
  vec3 col;
  Mat mat;
  float slack = 1;
};  // limb section: position along the limb, radius, front and back bulge; how much of the folds it gets
struct Fit {
  const Folds *folds = nullptr, *crook = nullptr;  // hanging, and in the hollow of the joint
  float slack = 1, sag = 0, size = 1, bone = .425f;  // how much of them; how far loose cloth drops below a limb held level; scale of the joint; length of a bone
  vec2 hem{0, 0};                                 // how much higher the end sits on the right and in front
  float press = 0;                                // ridge ironed into the front and the back
  bool mirror = false;
  const Sec *seat = nullptr;                      // what the first rows grow out of: the body, of which each trouser leg makes one half
  const float *joins = nullptr;                   // how far each of these rows keeps to it
  int seats = 0;
  float side = 0;                                 // right leg 1, left -1; 0 takes it whole, as an armhole
};  // how a garment sits on a limb
static void limb(Skin &sk, vec3 a, vec3 k, vec3 c, vec3 s0, vec3 s1, const LSec *q, int n, int seg, int c0, int c1, float fold = .25f, const Fit &fit = {}) {
  static thread_local Sec g[Skin::ROWS];
  static thread_local vec3 dir[Skin::ROWS];
  const int w = seg + 1;
  for (int i = 0; i < n; i++) {
    vec3 &d = dir[i], p = limbAt(a, k, c, q[i].t, d), s = i ? turned(g[i - 1].a, dir[i - 1], d) : projPlane(s0, d);
    if (q[i].t > 1.2f && dot(s1, s1) > 0) s = projPlane(lerp(norm(s), s1, .35f), d);
    if (fit.sag > 0) p += vec3{d.x * d.y, d.y * d.y - 1, d.z * d.y} * (fit.sag * q[i].slack * smooth(0, .4f, q[i].t));
    g[i] = {p, norm(s), {}, q[i].f, q[i].k, q[i].col, q[i].mat, 0, q[i].t * fit.bone, fold};
  }
  for (int i = 0; i < n; i++) {
    g[i].b = cross(g[i].a, dir[i]) * q[i].r;
    g[i].a = g[i].a * q[i].r;
  }
  sk.shape(g, n, seg);
  if (fit.folds) {
    float amp[Skin::ROWS];
    for (int i = 0; i < n; i++) amp[i] = q[i].slack * fit.slack;
    sk.hang(*fit.folds, g, amp, fit.mirror);
  }
  const vec3 d1 = norm(k - a), d2 = norm(c - k), in = d2 - d1;
  if (const float bent = sat((1 - dot(d1, d2)) * 1.15f); bent > .04f) {
    vec3 x, k0 = lerp(a, k, 1 - ROUNDED), k1 = lerp(k, c, ROUNDED), gap = k - limbAt(a, k, c, 1, x);
    if (fit.crook) sk.loosen();
    for (int j = 0; j < n; j++) {
      const float t = q[j].t - 1, r = q[j].r;
      if (fabsf(t) > .60f) continue;
      vec3 v = projPlane(in, dir[j]);
      const float l = len(v);
      if (l < .02f) continue;
      v = v / l;
      const vec3 side = cross(dir[j], v);
      float tight = 9;  // cloth on the inside of the bend cannot go past the middle of the curve: it is squeezed there and gives way to both sides
      if (fabsf(t) < ROUNDED) {
        const vec3 p1 = lerp(k - k0, k1 - k, (t + ROUNDED) / (2 * ROUNDED)) * 2, p2 = (k1 - k * 2 + k0) * 2;
        const float m = len(p1);
        tight = .92f * m * m * m / (len(cross(p1, p2)) + 1e-7f);
      }
      const float corner = .60f * expf(-t * t * 45), y = (t * fit.bone / fit.size - (fit.crook ? fit.crook->y0 : 0)) / .30f * Folds::R;
      const bool gathers = fit.crook && y > 0 && y < Folds::R - .01f;
      const float *A = gathers ? fit.crook->h[(int)y] : nullptr, *B = A ? A + Folds::C : nullptr, yf = y - (int)std::max(0.f, y), amp = bent * fit.size * fit.slack * q[j].slack,
                  turn = A ? atan2f(dot(v, g[j].b), dot(v, g[j].a)) / TAU + 1 : 0;
      for (int i = 0; i <= seg; i++) {
        vec3 &p = sk.P[j * w + i], o = p - g[j].c;
        const float e = dot(o, v);
        if (e < 0) p += gap * (corner * std::min(1.f, -e / r));
        else if (e > .5f * tight) {
          const float z = (e - .5f * tight) / (.5f * tight), over = e - tight * (.5f + .5f * z / (1 + z));
          p += side * (dot(o, side) * .40f * over / r) - v * over;
        }
        if (A) {
          float u = ((float)i / seg + 2 - turn) * Folds::C;
          const int m = (int)u;
          u -= m;
          const float h = amp * lerp(lerp(A[m % Folds::C], A[(m + 1) % Folds::C], u), lerp(B[m % Folds::C], B[(m + 1) % Folds::C], u), yf);
          p += o * (h / r);
          sk.H[j * w + i] += h;
        }
      }
    }
  }
  // half the body, closed along the middle, turns into a round leg
  auto half = [&](const Sec &e, vec2 o, vec3 &nn) {
    const float x = fit.side == 0 || o.x * fit.side > 0 ? o.x : fit.side * -.02f, d = o.y > 0 ? e.f : e.k;
    nn = norm(e.a * ((o.x * fit.side > 0 ? o.x : 0) / dot(e.a, e.a)) + e.b * (o.y / (d * dot(e.b, e.b))) + e.a * (fit.side * 1e-4f));
    return e.c + e.a * x + e.b * (o.y * d);
  };
  for (int j = 0; j < fit.seats; j++)
    for (int i = 0; i <= seg; i++) {
      vec3 &p = sk.P[j * w + i], nn;
      p = lerp(p, half(fit.seat[j], Skin::circle(seg, false)[i], nn), fit.joins[j]);
    }
  if (fit.press > 0)
    for (int j = 0; j < n; j++)
      for (int i : {seg / 4, seg * 3 / 4}) sk.P[j * w + i] += (sk.P[j * w + i] - g[j].c) * (fit.press * q[j].slack);
  if (fit.hem.x != 0 || fit.hem.y != 0) {
    const vec2 *o = Skin::circle(seg, false);
    for (int j = 0; j < n; j++) {
      const float e = smooth(q[n - 1].t - .26f, q[n - 1].t, q[j].t);
      if (e > 0)
        for (int i = 0; i <= seg; i++) sk.P[j * w + i] -= dir[j] * (e * (o[i].x * fit.hem.x + o[i].y * fit.hem.y));
    }
  }
  const size_t base = sk.mb->out->v.size();
  sk.finish(g, c0, c1);
  for (int j = 0; j < fit.seats && fit.side != 0; j++)
    for (int i = 0; i <= seg; i++) {
      vec3 nn, &to = sk.mb->out->v[base + j * w + i].n;
      half(fit.seat[j], Skin::circle(seg, false)[i], nn);
      sk.N[j * w + i] = to = norm(lerp(to, nn, fit.joins[j]));
    }
}

// Body silhouette by height above the pelvis: half width, front depth, back depth. The shoulders slope down from the neck to where the sleeves are set in.
static vec3 torso(float v, bool fem) {
  static const float M_[][4] = {{-.17f, .080f, .050f, .055f}, {-.10f, .155f, .096f, .122f}, {0, .162f, .102f, .128f},     {.09f, .150f, .101f, .099f},
                                {.18f, .145f, .106f, .091f},  {.28f, .160f, .121f, .104f},  {.36f, .172f, .125f, .115f},  {.41f, .177f, .112f, .114f},
                                {.445f, .171f, .090f, .101f}, {.470f, .138f, .073f, .088f}, {.492f, .094f, .063f, .074f}, {.512f, .066f, .060f, .060f}},
                     F_[][4] = {{-.17f, .080f, .050f, .058f}, {-.10f, .165f, .092f, .128f}, {0, .161f, .092f, .126f},     {.09f, .136f, .086f, .092f},
                                {.18f, .124f, .090f, .082f},  {.28f, .139f, .127f, .091f},  {.36f, .147f, .118f, .099f},  {.41f, .150f, .098f, .098f},
                                {.445f, .144f, .080f, .088f}, {.470f, .116f, .065f, .077f}, {.492f, .078f, .055f, .066f}, {.512f, .055f, .050f, .052f}};
  const float(*t)[4] = fem ? F_ : M_;
  const int n = std::size(M_);
  if (v <= t[0][0]) return {t[0][1], t[0][2], t[0][3]};
  for (int i = 1; i < n; i++)
    if (v <= t[i][0]) {
      float k = (v - t[i - 1][0]) / (t[i][0] - t[i - 1][0]);
      return {lerp(t[i - 1][1], t[i][1], k), lerp(t[i - 1][2], t[i][2], k), lerp(t[i - 1][3], t[i][3], k)};
    }
  return {t[n - 1][1], t[n - 1][2], t[n - 1][3]};
}
// Trousers and sleeves by position along the limb. detail: 0 at every level, 1 near and closest, 2 closest only; the rows crowd together where cloth gathers.
struct Cut {
  float t, slim, wide, f, k, slack, shade;
  int detail;
};
static const Cut TROUSERS[] = {{0, .066f, .066f, 1, 1.35f, 0, .94f, 0},          {.08f, .083f, .084f, .95f, 1.38f, .5f, .96f, 0},
                               {.14f, .087f, .090f, .98f, 1.30f, .8f, 1, 1},
                               {.20f, .088f, .094f, 1, 1.22f, 1, 1, 0},         {.28f, .086f, .095f, 1.02f, 1.14f, 1, 1, 1},       {.36f, .084f, .096f, 1.03f, 1.08f, 1, 1, 1},
                               {.54f, .078f, .094f, 1.05f, 1, 1, 1, 0},          {.70f, .072f, .091f, 1.05f, 1, 1, 1, 2},
                               {.82f, .069f, .089f, 1.05f, 1, 1, 1, 1},          {.90f, .067f, .087f, 1.06f, .98f, 1, 1, 2},
                               {.955f, .066f, .086f, 1.07f, .97f, 1, 1, 1},      {1.f, .065f, .0855f, 1.08f, .96f, 1, 1, 0},
                               {1.045f, .0645f, .0855f, 1.06f, .97f, 1, 1, 2},   {1.10f, .064f, .086f, 1.02f, 1, 1, 1, 1},
                               {1.17f, .063f, .0865f, .99f, 1.06f, 1, 1, 2},     {1.27f, .063f, .0875f, .96f, 1.11f, 1, 1, 1},
                               {1.42f, .061f, .0885f, .95f, 1.11f, 1, 1, 0},     {1.55f, .059f, .0895f, .97f, 1.06f, 1, 1, 1},
                               {1.65f, .058f, .0895f, 1.01f, 1.04f, 1, 1, 2},    {1.72f, .058f, .0900f, 1.07f, 1.02f, 1, 1, 1},
                               {1.79f, .058f, .0905f, 1.12f, 1, 1, 1, 2},        {1.85f, .0575f, .0900f, 1.01f, 1.02f, 1, .97f, 1},
                               {1.90f, .058f, .0905f, 1.03f, 1.05f, .8f, 1, 2},  {1.95f, .0585f, .0915f, 1.10f, 1.06f, .5f, 1, 0},
                               {1.985f, .059f, .092f, 1.13f, 1.07f, .3f, .95f, 1}, {2.f, .0585f, .0905f, 1.13f, 1.07f, .3f, .72f, 0}},
                 // slim: a bare arm, wide: cloth
                 SLEEVES[] = {{0, .030f, .030f, 1, 1, 0, 1, 0},             {.06f, .050f, .051f, 1, 1, .4f, 1, 0},     {.16f, .058f, .0600f, 1, 1, 1, 1, 0},
                              {.30f, .0555f, .0585f, 1.02f, 1, 1, 1, 1},    {.46f, .050f, .0550f, 1.06f, 1, 1, 1, 0},  {.62f, .046f, .0520f, 1.05f, 1, 1, 1, 1},
                              {.75f, .043f, .0500f, 1, 1, 1, 1, 2},         {.84f, .0415f, .0490f, 1, 1, 1, 1, 1},     {.90f, .0405f, .0482f, 1, 1, 1, 1, 2},
                              {.96f, .040f, .0478f, 1, 1.02f, 1, 1, 0},     {1.02f, .041f, .0476f, 1, 1.03f, 1, 1, 2}, {1.08f, .0425f, .0478f, 1.02f, 1, 1, 1, 1},
                              {1.15f, .0435f, .0480f, 1.04f, 1, 1, 1, 2},   {1.25f, .0435f, .0475f, 1.05f, 1, 1, 1, 1}, {1.40f, .0395f, .0455f, 1.03f, 1, 1, 1, 0},
                              {1.52f, .0355f, .0435f, 1, 1, 1, 1, 1},       {1.62f, .032f, .0420f, 1, 1, 1, 1, 2},     {1.71f, .0295f, .0410f, 1, 1, 1, 1, 1},
                              {1.79f, .028f, .0405f, 1, 1, .8f, 1, 0}};
// ---- what a face does by itself ----
float roll(int id, int k, int salt) {
  uint32_t h = (uint32_t)id * 0x9e3779b1u ^ (uint32_t)k * 0x85ebca6bu ^ (uint32_t)salt * 0xc2b2ae35u;
  h = (h ^ h >> 15) * 0x2c1b3c6du;
  h = (h ^ h >> 12) * 0x297a2d39u;
  return (h >> 8 & 0xffff) / 65536.f;
}
// Time goes in stretches of a length of his own, and somewhere in most of them he blinks, now and then twice.
float blinkAt(float t, int id) {
  const float P = 3.0f + 2.4f * roll(id, 0, 1), x = t / P + roll(id, 0, 2);
  const int k = (int)floorf(x);
  if (roll(id, k, 3) < .08f) return 0;
  const auto lid = [](float s) {  // quick to shut, slower to open
    const float o = 1 - sat((s - .105f) / .24f);
    return s < .075f ? smooth(0, .075f, s) : o * o;
  };
  const float s = (x - k - .74f * roll(id, k, 4)) * P;
  return s < 0 || s > .75f ? 0 : std::max(lid(s), roll(id, k, 5) < .13f ? .9f * lid(s - .36f) : 0.f);
}
bool eyesTo(const Skel &s, vec3 at, vec2 &a) {
  const vec3 h = s.j[J_HEAD], f = norm(s.j[J_LOOK] - h), u = norm(projPlane(h - s.j[J_NECK], f)), r = cross(f, u), d = at - h - u * (EYE.y * .9f);
  const float x = dot(d, f);
  a = {atan2f(dot(d, r), x), atan2f(dot(d, u), sqrtf(x * x + dot(d, r) * dot(d, r)))};
  return x > 0 && fabsf(a.x) < .95f && a.y > -.70f && a.y < .55f;
}
// The eyes rest on one thing for a third of a second to a second and a half and then jump to the next in a twentieth of a second. They stay with a person for a
// few of these rests, moving about in his face, and then go elsewhere for a while: after five seconds and a half at the latest, or it would be staring.
void gazeAt(Expr &e, float t, int id, const vec2 *to, float share) {
  static constexpr float D = .92f;
  const float x = t / D + roll(id, 0, 6);
  int k = (int)floorf(x);
  const auto edge = [&](int i) { return i + .72f * roll(id, i, 7); };
  if (x < edge(k)) k--;
  const auto spot = [&](int i) {
    const float a = roll(id, i, 8) * 2 - 1, b = roll(id, i, 9) * 2 - 1;
    if (to && (i >> 1 & 3) != (id & 3) && roll(id, i >> 1, 10) < share / .75f && roll(id, i, 11) > .08f) return vec2{to->x + .020f * a, to->y + .020f * b - .010f};
    return vec2{.05f * a + .20f * a * fabsf(a), -.035f + .06f * b - (to && roll(id, i, 12) < .5f ? .10f : 0)};
  };
  const vec2 p = spot(k - 1), q = spot(k);
  const float w = smooth(0, 1, (x - edge(k)) * D / .05f);
  e.yaw = clampf(lerp(p.x, q.x, w), -EYE_YAW, EYE_YAW);
  const float side = 1 - .35f * (e.yaw * e.yaw) / (EYE_YAW * EYE_YAW);  // the opening is narrow towards its corners
  e.pitch = clampf(lerp(p.y, q.y, w), -EYE_DOWN * side, EYE_UP * side);
}
// Every group of vowels is a syllable: the jaw drops for it, more for an a than for an i, and in a stressed word more than in a small one. B, m and p shut the
// lips, o and u round them, a comma is a short pause and the end of a sentence a long one.
void sayLine(Expr &e, const char *text, float t, float dur, float loud) {
  if (t <= 0 || t >= dur) return;
  struct Kind {
    float len, open, wide, shut;
  };
  const auto kind = [](char c) -> Kind {
    if (c >= 'A' && c <= 'Z') c += 32;
    switch (c) {
      case 'a': return {1.1f, 1.f, .15f, 0};
      case 'o': return {1.1f, .80f, -.9f, 0};
      case 'e': return {1, .62f, .55f, 0};
      case 'i': case 'y': return {1, .46f, .65f, 0};
      case 'u': return {1, .48f, -.9f, 0};
      case 'w': return {1, 0, -.9f, 0};
      case 'b': case 'm': case 'p': return {1, 0, 0, 1};
      case 'f': case 'v': return {.9f, 0, 0, .7f};
      case ' ': return {.5f, 0, 0, 0};
      case ',': case ';': case ':': return {4, 0, 0, 0};
      case '.': case '!': case '?': return {6, 0, 0, 0};
      case '-': return {2, 0, 0, 0};
      case '\'': case '"': return {0, 0, 0, 0};
    }
    return c >= '0' && c <= '9' ? Kind{3, .6f, .2f, 0} : Kind{.8f, 0, 0, 0};
  };
  float all = 0;
  const char *end = text;
  for (const char *c = text; *c; c++)
    if (const Kind k = kind(*c); all += k.len, k.len < 4 && k.len != .5f) end = c;  // the pause after the last word is no part of it
  for (const char *c = end + 1; *end && *c; c++) all -= kind(*c).len;
  if (all <= 0) return;
  const float at = t / dur * all, pace = all / dur;                          // letters gone by, and letters a second
  const float hw = std::max(1.5f, .10f * pace), hs = std::max(1.f, .055f * pace);  // half as long as a vowel and a closed mouth take
  float jaw = 0, wide = 0, shut = 0, x = 0;
  int word = 0, letters = 0;
  const auto near_ = [](float d) { d = 1 - d * d; return d > 0 ? d * d : 0; };
  for (const char *c = text; c <= end && x < at + 8; c++) {
    const Kind k = kind(*c);
    if (*c == ' ') word++, letters = 0;
    else if (!letters)
      while (c[letters] && c[letters] != ' ') letters++;
    const float d = at - x - k.len * .5f;
    x += k.len;
    if (d > 8) continue;
    const float stress = lerp(.55f, 1.f, roll(word, (int)all, 13)) * (letters < 4 ? .72f : 1);
    jaw = std::max(jaw, k.open * stress * near_(d / hw));
    wide += k.wide * near_(d / (hw * 1.3f));
    shut = std::max(shut, k.shut * near_(d / hs));
  }
  jaw *= 1 - shut;
  e.jaw = std::max(e.jaw, sat(.36f * loud * jaw));
  e.lips = clampf(e.lips + .75f * wide * (1 - .5f * shut), -1, 1);
}
void chatter(Expr &e, float t, int id, float loud) {
  // Nobody reads these. They are here for their rhythm.
  static const char *const S_[] = {"So I told him, forget about it, you can keep the deposit.", "Yeah. No, I know.", "It was twenty dollars last week, and now, what, it's thirty?",
                                   "She moved out to Queens, near her mother.", "Wait, which one? The tall guy?", "I waited forty minutes for that bus, and then two of them came.",
                                   "Right.", "You have to try the place on Ninth, I mean it, best soup in the city.", "He never calls. Not once.", "Well, that's what I said.",
                                   "They're tearing the whole building down in the spring.", "Oh, come on! Again?"};
  static constexpr float P = 4.3f;  // seconds for one of them and the pause after it
  const float x = t / P + roll(id, 0, 14);
  const int k = (int)floorf(x);
  const char *s = S_[(int)(roll(id, k, 15) * std::size(S_))];
  const float dur = std::min(P * .92f, strlen(s) * .064f), free = P - dur;
  sayLine(e, s, (x - k) * P - free * roll(id, k, 16) * .8f, dur, loud * lerp(.8f, 1.1f, roll(id, k, 17)));
}
// ---- what things are made of ----
static void dress(Look &l);
static Finish cloth(vec3 c, int fab, float fold = .15f) { return S(c, M_CLOTH, fold, 0, fab / 255.f); }
static Finish flesh(vec3 c, float blood = 0, int more = 0) { return S(c, M_SKIN, .5f + .5f * blood, 0, (F_PERSON | more) / 255.f); }  // blood: 1 flushed, 0 plain, -1 overgrown with beard
Cloths clothsOf(const Look &L) {
  const int tt = L.topT, w = L.wear;
  auto blue = [](vec3 c) { return c.z > c.x * 1.22f && c.z > c.y * 1.1f && c.z > .19f && c.z < .62f; };
  auto hide = [](vec3 c) { return c.x < .46f && (c.x > c.z * 1.7f || std::max(c.x, c.z) < .15f); };
  const bool suit = L.pants.x == L.top.x && L.pants.y == L.top.y && L.pants.z == L.top.z;
  Cloths k;
  k.top = tt == 0   ? (suit ? F_CANVAS : F_JERSEY)
          : tt == 1 ? F_JERSEY
          : tt == 3 || tt == 4 ? F_WOOL
          : tt > 4 || (w & WR_BELT) ? F_NYLON
          : L.hero || L.fem ? F_WOOL
          : w & WR_APRON ? F_CANVAS
          : hide(L.top) ? F_LEATHER
          : blue(L.top) ? F_DENIM : F_CANVAS;
  k.slv = tt == 0 ? F_JERSEY : L.hero && tt == 2 ? F_LEATHER : k.top;
  k.legs = L.hero                                                        ? (L.outfit.style[1] < 2 ? F_DENIM : L.outfit.style[1] == 3 ? F_NYLON : F_CANVAS)
           : L.stripes || (tt == 6 && suit)                              ? F_NYLON
           : tt == 4 || (w & (WR_BELT | WR_BRASS))                       ? F_WOOL
           : !(suit && !tt) && blue(L.pants)                             ? F_DENIM
           : L.skirt || (tt == 3 && std::max(L.pants.x, L.pants.z) < .2f) ? F_WOOL
                                                                         : F_CANVAS;
  static const uint8_t H[] = {F_HAIR, F_KNIT, F_CANVAS, F_CANVAS, F_WOOL, F_JERSEY, F_WOOL, F_CANVAS, F_CANVAS};
  k.hat = L.hatT == 5 ? k.top : H[L.hatT];
  k.bag = L.bag == 1 ? F_CANVAS : F_LEATHER;
  k.shoe = L.shoeT == 5 ? F_NYLON : L.shoeT == 0 || L.shoeT == 3 ? F_CANVAS : F_LEATHER;
  if (L.hero)
    for (uint8_t *f : {&k.top, &k.slv, &k.legs, &k.hat, &k.bag, &k.shoe})
      if (*f != F_DENIM) *f |= F_BRIGHT;
  return k;
}
CloseUps gClose;
int closeHeads() {
  int n = 0;
  for (auto &f : HEAD[2])
    for (const Mesh &x : f) n += !x.v.empty();
  return n;
}
bool closeHead(const Look &l) { return !HEAD[2][faceIndex(l)][ageOf(l.age)].v.empty(); }
static bool closeParts(const Look &l, bool make) {  // whether all that he needs at the closest level is there; if not, and if it may, makes one part of it
  static uint32_t rest;
  const bool head = closeHead(l), hair = l.hairT == 3 || !HAIR[l.hairT][l.cut % CUTS[l.hairT]][l.hatT > 0][2].v.empty();
  const uint32_t need = 1u << l.hatT | 512u << l.shoeT | (l.glasses ? 65536u << std::min(std::max(l.specs, 0), SP_N - 1) : 0);
  if (head) headMesh(2, faceIndex(l), l.fem, l.age);  // so that it stays until the others have come
  if (head && hair && (rest & need) == need) return true;
  if (!make) return false;
  gClose.made = gClose.now;
  if (!head) headMesh(2, faceIndex(l), l.fem, l.age);
  else if (!hair) hairMesh(l.hairT, l.cut, l.hatT > 0, 2);
  else {
    if (l.hatT) hatMesh(l.hatT, 2);
    if (l.glasses) specsMesh(std::min(std::max(l.specs, 0), SP_N - 1), 2);
    shoeMesh(l.shoeT, 2), handMesh(0, 2), handMesh(1, 2);
    rest |= need;
  }
  return false;
}
void CloseUps::frame(bool off) {
  now++;
  One was[MOST], *best;
  const int k = n;
  std::copy(on, on + n, was);
  n = 0;
  if (off) {
    m = 0;
    return;
  }
  for (int i = 0; i < k; i++) {  // out of sight for a moment: his place is kept as long as nobody else needs it
    const int at = (int)(std::find_if(asked, asked + m, [&](const One &a) { return a.key == was[i].key; }) - asked);
    if (at < m || ++was[i].gone > 90 || m >= (int)std::size(asked)) continue;
    asked[m++] = was[i];
  }
  const auto rank = [&](const One &a, bool talk) {  // the lower the better, 99 not at all
    const bool had = std::any_of(was, was + k, [&](const One &w) { return w.key == a.key; });
    if (talk ? !a.talks || a.d > (had ? TALK + 1 : TALK) : a.d > (had ? FAR_ : NEAR_)) return 99.f;
    return a.d - (had ? EDGE : 0) + (a.gone ? 20 : 0);
  };
  for (int turn = 0; turn < CAST + CROWD && n < MOST; turn++) {
    const bool talk = turn < CAST;
    best = nullptr;
    float low = 99;
    for (int i = 0; i < m; i++)
      if (const float r = rank(asked[i], talk); r < low && std::none_of(on, on + n, [&](const One &o) { return o.key == asked[i].key; })) low = r, best = asked + i;
    if (best) on[n++] = *best;
  }
  m = 0;
}
int CloseUps::lod(int key, const Look &l, float d, bool talks, int lod) {
  if (l.hero || !now || d > TALK + 1) return lod;
  if (m < (int)std::size(asked)) asked[m++] = {key, d, talks, 0};
  if (std::none_of(on, on + n, [&](const One &o) { return o.key == key; })) return lod;
  return closeParts(l, made != now) ? -1 : lod;
}
int lodFor(float dist) { return dist < 12 ? 0 : dist < 34 ? 1 : 2; }  // which level of detail suits a person this far from the camera
void drawPerson(MB &m, const Skel &s, const Look &in, int lod, const Expr &expr) {
  Look own;
  if (!in.hero) dress(own = in);
  const Look &L = in.hero ? in : own;
  const vec3 *j = s.j;
  static thread_local Skin sk;
  sk.mb = &m;
  const int Q = L.hero || lod < 0 ? 2 : lod ? 0 : 1, sg = Q == 2 ? 20 : Q ? 14 : 8, tt = L.topT;
  const float bk = L.bulk;
  const Cloths fab = clothsOf(in);
  vec3 hr = norm(j[J_HIPR] - j[J_HIPL]), sr = norm(j[J_SHR] - j[J_SHL]), up = norm(j[J_CHEST] - j[J_PELVIS]), nu = norm(j[J_NECK] - j[J_CHEST]),
       hf = norm(cross(up, hr)), sf = norm(cross(nu, sr)), pv = j[J_PELVIS], ch = j[J_CHEST], hd = j[J_HEAD];
  const float lift = .50f * sat(1 + dot(up, norm(j[J_KNL] + j[J_KNR] - j[J_HIPL] - j[J_HIPR])) - .15f);  // the front of a top rides up as the hips fold
  auto ring = [&](float v, float lo, float ex, vec3 col, Mat mt = M_CLOTH) {  // body cross-section at height v, loosened by a factor plus a margin
    float t = smooth(0, .34f, v);
    vec3 r = norm(lerp(hr, sr, t)), f = norm(lerp(hf, sf, t)), w = torso(v, L.fem);
    w.y += L.belly * .085f * expf(-(v - .13f) * (v - .13f) * 60);
    vec3 c = v < .28f ? pv + up * v : v > .44f ? ch + nu * (v - .36f) : ch + up * (-.5f * (.44f - v) * (.44f - v) / .16f) + nu * (.5f * (v - .28f) * (v - .28f) / .16f);  // the back bends in a curve
    float b = v > .44f ? lerp(1.f, bk, .4f) : bk;
    if (L.broad != 0 || L.seat != 0) {
      const float hips = 1 + .09f * L.seat * hump(v + .07f, .13f);
      w = vec3{w.x * (1 + .06f * L.broad * smooth(.10f, .34f, v) * smooth(.485f, .44f, v)), w.y, w.z * hips} * vec3{hips, 1, 1};
    }
    return Sec{c, r * (w.x * lo * b + ex), f, w.y * lo * b + ex, w.z * lo * b + ex, col, mt, 0, v, .13f + .8f * lift * expf(-(v - .04f) * (v - .04f) * 45)};
  };
  const bool tucked = tt == 0 && (L.wear & WR_TIE);  // a dress shirt
  auto over = [&](Sec c, float v) {  // a hem below the hips hangs over the thighs instead of cutting into them
    if (tt == 3 || tucked) return c;
    for (int q = 0; q < 2 && v < .03f; q++) {
      vec3 hp = j[q ? J_HIPR : J_HIPL], d = norm(j[q ? J_KNR : J_KNL] - hp),
           o = hp + d * std::min(.22f, std::max(0.f, -v + .01f) / std::max(.35f, -dot(d, up))) - c.c;
      float r = lerp(.087f, .096f, sat((L.baggy - 1) / .55f)) * lerp(1.f, bk, .7f) + .013f, fe = dot(o, hf) + r, w = len(c.a),
            we = std::min(fabsf(dot(o, hr)) + r, w + .05f);
      c.f = std::max(c.f, std::min(fe, c.f + .10f));
      if (we > w) c.a = c.a * (we / w);
    }
    c.sq = smooth(.06f, -.08f, v) * .9f;
    float up_ = lift * smooth(.10f, -.10f, v);
    c.b = c.b + up * up_;
    c.k *= 1 - .22f * up_;
    return c;
  };
  // Which folds are his, and how his clothes sit on him: nobody's hem is level. Taken from the look, so it stays the same for good.
  uint32_t who = (uint32_t)L.face * 73 + (uint32_t)L.cut * 151 + (uint32_t)(L.age * 1000);
  for (float f : {in.scale, in.bulk, in.baggy, in.top.x, in.pants.y}) who = (who ^ (uint32_t)(int)(f * 4096)) * 16777619u;
  who ^= who >> 15;
  const vec2 lean{(who >> 20 & 255) / 127.5f - 1, (who >> 12 & 255) / 127.5f - 1};
  // a point on the pair of thighs and shins, for coats and skirts that hang around both
  auto drape = [&](float t, float r, vec3 col) {
    vec3 dl, dr, a = limbAt(j[J_HIPL], j[J_KNL], j[J_ANL], t, dl), b = limbAt(j[J_HIPR], j[J_KNR], j[J_ANR], t, dr), d = norm(dl + dr),
                 x = norm(projPlane(hr, d)), y = cross(x, d), q = b - a;
    float h = fabsf(dot(q, x)) * .5f + r, g = fabsf(dot(q, y)) * .5f + r * .92f;
    return Sec{(a + b) * .5f, x * h, y, g, g, col, M_CLOTH, 0, -.03f - t * .425f, .10f};
  };
  static thread_local Sec g[Skin::ROWS];
  static thread_local LSec l[Skin::ROWS];
  int n = 0;
  vec3 T = L.top * std::min(1.f, .62f / std::max(L.top.x, std::max(L.top.y, L.top.z))), dk = T * .82f;  // white cloth is kept below burning out in the sun
  sk.lr = lerp(.088f, .100f, sat((L.baggy - 1) / .55f)) * lerp(1.f, bk, .7f) * (1 + .05f * L.seat) + (Q ? .012f : .030f);  // few columns cut the corners
  for (int q = 0; q < 2; q++) {
    sk.la[q] = j[q ? J_HIPR : J_HIPL];
    sk.ld[q] = norm(j[q ? J_KNR : J_KNL] - sk.la[q]);
  }

  // the cut of the top: its hem, how loose it is, what shows at the neck
  const bool coat = tt == 3;
  float hem = tt == 0 ? (tucked ? .010f : L.skirt ? -.02f : -.090f) : tt == 1 ? -.075f : tt == 2 || coat ? -.10f : tt == 4 ? -.17f : tt == 5 ? -.045f : tt == 6 ? -.055f : 0;
  float lo = tt == 0 ? 1.05f : tt == 1 ? 1.09f : tt == 2 ? 1.09f : coat ? 1.09f : tt == 4 ? 1.06f : tt == 5 ? 1.13f : 1.08f;
  float ex = tt == 5 ? .022f : tt == 0 ? .006f + .010f * (L.baggy > 1.3f) : .011f;
  if (L.hero && tt == 0) {
    ex = .016f;
    if (!L.longS) { lo = 1.14f; hem = -.125f; }
  }
  const bool ribbed = tt == 1 || tt == 6, lapels = tt == 4 || (coat && !(L.wear & WR_BRASS)), folded = lapels || (tt == 2 && (L.open || (L.wear & WR_BELT)));  // collar turned down
  const vec3 shirt = tt == 4 ? vec3{.62f, .62f, .60f} : L.wear & WR_SCARF ? T * .30f : L.top2;  // under a suit or a coat
  if (lod > 1) {  // a small figure: rings from hem to neck, four limbs and a head, in the shapes and colours of the level before
    const bool tiny = lod > 2, shorts = L.wear & WR_SHORTS, vest = L.wear & WR_VEST, cuffs = !(tt == 0 && !tucked);
    const float fat = tiny ? 1.07f : 1.03f, wb = sat((L.baggy - 1) / .55f), th = lerp(1.f, bk, .7f) * (L.fem ? 1.03f : 1.f);  // few corners make a slim figure
    const Finish top = cloth(T, fab.top), skin = flesh(L.skin);
    // hips or whatever hangs from them
    if (coat) {
      const float rd = .106f * lerp(1.f, bk, .8f);
      g[n++] = drape(.98f, rd + .016f, T * .85f);
      g[n++] = drape(.46f, rd + .007f, T);
      g[n++] = ring(-.06f, lo, ex, T);
    } else if (L.skirt) {
      g[n++] = drape(1.10f * (1 - .30f * lift), .112f, L.pants * .85f);
      g[n++] = drape(.50f * (1 - .30f * lift), .096f, L.pants);
      g[n++] = ring(std::max(hem, -.06f) + .02f, 1, .004f, L.pants);
      hoops(m, g, n, N_SEG[tiny], cloth(L.pants, fab.legs), fat);
      n = 0;
    } else if (tt != 4) {
      g[n++] = ring(-.165f, .84f, .002f, L.pants * .9f);
      g[n++] = ring(hem + .03f, 1, tucked ? .012f : .004f, L.pants);
      hoops(m, g, n, N_SEG[tiny], cloth(L.pants, fab.legs), fat);
      n = 0;
    }
    if (!coat) g[n++] = over(ring(hem, lo, ex + (tt == 0 && !tucked ? .010f : 0) + .014f * (tt == 4), T * .88f), hem);
    if (vest) {
      g[n++] = ring(-.045f, lo, ex, T);
      hoops(m, g, n, N_SEG[tiny], top, fat);
      n = 0;
    }
    const auto front = [&](float v, float x, float off) {  // on the chest, x to the right
      const Sec e = ring(v, lo, ex, {});
      return e.c + sr * x + sf * (e.f * (tiny ? .97f : 1.02f) * sqrtf(std::max(0.f, 1 - x * x / dot(e.a, e.a))) + off);
    };
    static const float V2[] = {-.045f, .05f, .18f, .34f, .43f, .465f, .505f}, V3[] = {-.045f, .16f, .37f, .45f, .505f};  // the rows of the trunk
    {
      const vec3 body = vest ? vec3{.80f, .27f, .03f} : tt == 5 ? T * .95f : T;
      for (int i = !vest; i < (tiny ? 5 : 7); i++) {
        const float v = tiny ? V3[i] : V2[i];
        g[n++] = ring(v, v > .46f ? lerp(lo, 1.f, .7f) : lo, v > .46f ? ex * .45f : ex, v > .44f ? T : body);
      }
      hoops(m, g, n, N_SEG[tiny], vest ? cloth(body, F_NYLON) : top, fat);
    }
    // a strip down the front from v0 to v1, through the same heights as the trunk; x: its middle and half its width at a height
    const auto panel = [&](float v0, float v1, vec3 col, float off, const auto &x) {
      const float *V = tiny ? V3 : V2;
      uint32_t k = 0;
      for (int i = -1; i < (tiny ? 5 : 7); i++) {
        const float v = i < 0 ? v0 : V[i];
        if (i >= 0 && (v < v0 + .02f || v > v1 - .02f)) continue;
        const vec2 h = x(v);
        sk.put(front(v, h.x - h.y, off), sf, {0, v}, col, M_CLOTH);
        const uint32_t l_ = sk.put(front(v, h.x + h.y, off), sf, {h.y * 2, v}, col, M_CLOTH);
        if (k) m.tri(k - 1, k, l_), m.tri(k - 1, l_, l_ - 1);
        k = l_;
      }
      const vec2 h = x(v1);
      sk.put(front(v1, h.x - h.y, off), sf, {0, v1}, col, M_CLOTH);
      const uint32_t l_ = sk.put(front(v1, h.x + h.y, off), sf, {h.y * 2, v1}, col, M_CLOTH);
      m.tri(k - 1, k, l_), m.tri(k - 1, l_, l_ - 1);
    };
    sk.fab = F_CANVAS;
    if (!(L.wear & WR_SCARF)) {
      if (tt == 4 || (coat && lapels) || (tt == 2 && L.open)) {
        const bool wide_ = L.open && tt != 4;
        const float low = tt == 4 ? .14f : !wide_ ? .26f : coat ? -.02f : hem + .005f;
        panel(low, .488f, shirt, wide_ && !coat ? .014f : .006f, [=](float v) { return vec2{0, wide_ ? .034f + .014f * smooth(.25f, .46f, v) : .048f * powf(sat((v - low) / (.46f - low)), .8f)}; });
        if (tt == 4 && !tiny) panel(low, .480f, L.trim, .011f, [](float) { return vec2{0, .012f}; });
      } else if (tucked && !tiny)
        panel(.055f, .480f, L.trim, .006f, [](float v) { return vec2{0, lerp(.017f, .010f, sat(v * 2))}; });
    }
    const auto lap = [&](std::initializer_list<Sec> rows, float a0, float a1, vec3 col, float off) {  // what goes on below the hips, between two angles from the middle
      uint32_t k = 0;
      for (const Sec &e : rows) {
        const vec3 f = norm(e.b), l = e.c + f * off;
        sk.put(l + e.a * sinf(a0) + e.b * (e.f * cosf(a0)), f, {0, e.v}, col, M_CLOTH);
        const uint32_t l_ = sk.put(l + e.a * sinf(a1) + e.b * (e.f * cosf(a1)), f, {.12f, e.v}, col, M_CLOTH);
        if (k) m.tri(k - 1, k, l_), m.tri(k - 1, l_, l_ - 1);
        k = l_;
      }
    };
    if (coat && L.open && !(L.wear & WR_SCARF)) lap({ring(-.02f, lo, ex, {}), drape(.46f, .113f, {}), drape(.92f, .122f, {})}, -.24f, .24f, shirt, .010f);
    if (L.wear & WR_APRON)
      for (float o : {-1.f, 1.f}) {
        panel(.02f, .33f, L.trim, .012f, [=](float v) { const float h = lerp(.062f, .036f, sat(v / .3f)); return vec2{o * h, h}; });
        lap({ring(.03f, lo, ex, {}), drape(.18f, .156f, {}), drape(.74f, .134f, {})}, o < 0 ? -.86f : 0, o < 0 ? 0 : .86f, L.trim, .018f);
      }
    if ((L.wear & WR_BELT) && !tiny) {
      const Sec e[] = {ring(-.006f, lo, ex + .005f, {.030f, .029f, .032f}), ring(.040f, lo, ex + .005f, {.030f, .029f, .032f})};
      hoops(m, e, 2, N_SEG[0], cloth(e[0].col, F_LEATHER), fat);
    }
    if (vest && !tiny) {
      Sec e[] = {ring(.050f, lo, ex + .004f, {.62f, .64f, .62f}), ring(.092f, lo, ex + .004f, {.62f, .64f, .62f})};
      hoops(m, e, 2, N_SEG[tiny], cloth(e[0].col, F_NYLON), fat);
    }
    if (L.wear & WR_SCARF) {
      Sec e[] = {ring(.490f, 1, .038f, L.top2 * .85f), ring(.506f, 1, .042f, L.top2), ring(.545f, 1, .016f, L.top2 * .9f)};
      e[0].c -= nu * .030f;
      hoops(m, e, 3 - tiny, N_SEG[tiny], cloth(L.top2, F_KNIT), 1);
    } else if (tt == 1 && L.hatT != 5) {  // the hood on the shoulders
      Sec e[] = {ring(.450f, 1, .004f, T * .8f), ring(.500f, 1, .034f, T), ring(.535f, 1, .012f, T * .7f)};
      for (Sec &x : e) x.f *= .72f, x.k *= 1.25f;
      hoops(m, e, 3 - tiny, N_SEG[tiny], top, 1);
    }

    const auto bone = [&](vec3 a, vec3 k, vec3 c, vec3 to, float t, float r, vec3 col, float f = 1, float b = 1) {
      vec3 d, p = limbAt(a, k, c, t, d), x = norm(projPlane(to, d));
      return Sec{p, x * r, cross(x, d) * r, f, b, col, M_CLOTH, 0, t * .4f};
    };
    for (int q = 0; q < 2; q++) {
      const vec3 hp = j[q ? J_HIPR : J_HIPL], kn = j[q ? J_KNR : J_KNL], an = j[q ? J_ANR : J_ANL], f = norm(j[q ? J_TOER : J_TOEL] - an), u = norm(projPlane(an - j[q ? J_SOR : J_SOL], f)), sd = cross(f, u);
      const int seg = tiny ? 4 : 6;
      const float z = tiny ? 1.13f : 1.03f, t0 = coat ? 1.f : L.skirt ? 1.06f * (1 - .30f * lift) : tiny ? .08f : .02f;  // what a coat hides must not come through it
      const vec3 end = an - u * (L.skirt || shorts ? -.005f : lerp(.022f, .040f, wb));
      n = 0;
      const auto cut = [&](float t, float slim, float wide, vec3 c, float f_ = 1, float k_ = 1) { g[n++] = bone(hp, kn, end, hr, t, lerp(slim, wide, wb) * th * z, c, f_, k_); };
      const auto calf = [&](float t, float r, vec3 c, float f_ = 1, float k_ = 1) { g[n++] = bone(hp, kn, end, hr, t, r * (L.fem ? .97f : 1) * z, c, f_, k_); };
      if (L.skirt || shorts) {
        const vec3 c = L.skirt ? L.trim : L.skin;
        if (shorts) {
          if (!tiny) cut(.04f, .072f, .072f, L.pants * .95f);
          cut(tiny ? .10f : .30f, .090f, .100f, L.pants, 1, 1.1f);
          cut(1.02f, .078f, .104f, L.pants * .85f);
          hoops(m, g, n, seg, cloth(L.pants, fab.legs));
          n = 0;
        }
        calf(shorts ? .96f : t0, .053f, c);
        if (!tiny && shorts) calf(1.06f, .0525f, c);
        calf(1.34f, .0515f, c, .87f, 1.27f);
        calf(1.98f, .0335f, c);
        hoops(m, g, n, seg, c.x == L.skin.x ? flesh(c) : cloth(c, F_JERSEY));
      } else {
        if (coat || !tiny) cut(t0, .066f, .078f, L.pants * (coat ? .8f : .95f), 1, 1.2f);
        else cut(t0, .083f, .090f, L.pants, 1, 1.25f);
        if (!coat && !tiny) cut(.24f, .087f, .095f, L.pants, 1, 1.18f);
        if (!coat) cut(1, .065f, .0855f, L.pants);
        if (!tiny) cut(1.5f, .060f, .089f, L.pants);
        cut(1.98f, .0585f, .0910f, L.pants * .9f, 1.1f, 1.05f);
        hoops(m, g, n, seg, cloth(L.pants, fab.legs));
      }
      const auto box = [&](vec3 c, float w, float h, vec3 col) { return Sec{c, sd * w + u * h, u * h - sd * w, 1, 1, col}; };
      const vec3 rand_ = L.shoeT == 0 || L.shoeT > 2 ? lerp(L.shoe, L.sole, .35f) : L.shoe;  // the sole is most of what shows of a sneaker
      const float up_ = L.shoeT == 2 ? .012f : 0;
      const Sec b[] = {box(an - u * .040f - f * .070f, .036f, .040f, rand_), box(an - u * (.034f - up_) + f * .030f, .042f, .044f + up_, lerp(L.shoe, rand_, .5f)), box(an - u * .060f + f * .180f, .034f, .018f, rand_)};
      if (tiny) {
        const Sec e[] = {b[0], b[2]};
        hoops(m, e, 2, 4, cloth(rand_, fab.shoe));
      } else
        hoops(m, b, 3, 4, cloth(L.shoe, fab.shoe), 1, true, true);
    }
    const vec3 slv = cuffs ? T : L.longS ? L.top2 : L.skin;
    const bool arm = !cuffs && !L.longS;
    const float am = lerp(1.f, bk, .6f) * (L.fem ? .88f : 1.f), wide = tt == 0 ? (tucked ? 1.05f : .97f) : tt == 5 ? 1.30f : tt == 1 || tt == 6 ? 1.13f : tt == 4 ? 1.04f : tt == 2 ? 1.08f : 1.12f;
    for (int q = 0; q < 2; q++) {
      const float o = q ? 1.f : -1.f, z = tiny ? 1.22f : 1.05f;
      const int seg = tiny ? 3 : 5;
      const vec3 sh = j[q ? J_SHR : J_SHL] - nu * .020f - sr * (o * .040f), el = j[q ? J_ELR : J_ELL], ha = j[q ? J_HAR : J_HAL], d = norm(ha - el), to = fabsf(dot(norm(el - sh), sf)) < .8f ? sf : nu;
      n = 0;
      const auto cut = [&](float t, float r, vec3 c) { g[n++] = bone(sh, el, ha, to, t, r * am * z, c); };
      if (!cuffs) {
        if (!tiny) cut(.05f, .048f, T * .97f);
        cut(tiny ? .13f : .20f, .0665f, T);
        cut(.76f, .0690f, T * .86f);
        hoops(m, g, n, seg, top);
        n = 0;
        cut(.66f, .046f, slv);
      } else {
        if (!tiny) cut(.05f, .044f, T * .97f);
        cut(tiny ? .13f : .20f, .0600f * wide, T);
      }
      cut(1, cuffs ? .0480f * wide : .0425f, slv);
      if (!tiny) cut(1.5f, cuffs ? .0445f * wide : .0365f, slv);
      cut(cuffs ? 1.90f : 1.99f, cuffs ? .0385f * wide : .0275f, slv * (cuffs ? .85f : 1));
      hoops(m, g, n, seg, arm ? skin : cloth(slv, fab.slv));
      vec3 pm = projPlane(j[q ? J_PMR : J_PML] - ha, d);
      pm = dot(pm, pm) > 1e-5f ? norm(pm) : norm(projPlane(sr, d));
      const vec3 x = cross(d, pm) * (.034f * am), y = pm * (.015f * am);
      const Sec e[] = {{ha - d * .02f, x * .72f + y, y - x * .72f, 1, 1, L.skin}, {ha + d * .07f, x * 1.1f + y, y - x * 1.1f, 1, 1, L.skin}, {ha + d * .15f + pm * .025f, x * .8f + y * .6f, y * .6f - x * .8f, 1, 1, L.skin * .95f}};
      if (tiny) {
        const Sec w[] = {e[0], e[2]};
        hoops(m, w, 2, 3, skin);
      } else
        hoops(m, e, 3, 4, skin);
    }

    // neck, head, hair and hat are one mesh
    const vec3 fw = norm(j[J_LOOK] - hd), hu = norm(projPlane(norm(hd - j[J_NECK]), fw)), whisker = L.hair * .72f;
    const bool shaded = L.glasses && L.specs >= SP_SUN;
    Finish pal[C_N];
    pal[C_SKIN] = skin;
    pal[C_IRIS] = flesh(shaded ? vec3{.05f, .045f, .04f} : L.skin * (L.glasses ? .50f : .62f));
    pal[C_BROW] = flesh(lerp(L.skin, whisker, L.beard == 2 ? .85f : L.beard == 3 ? .30f : 0));
    pal[C_TIP] = L.beard == 1 ? flesh(lerp(L.skin, whisker, .8f)) : pal[C_BROW];
    pal[C_LIP] = flesh(L.fem ? lerp(L.skin * vec3{.90f, .70f, .68f}, vec3{.60f, .20f, .20f}, .30f) : L.beard == 2 ? pal[C_BROW].col : L.skin * vec3{.84f, .72f, .70f});
    pal[C_HAIR] = cloth(L.hair * .92f, F_HAIR);
    pal[C_LACE] = flesh(lerp(L.skin, L.hair, L.hairT == 3 ? .62f : .35f));
    pal[C_HAT] = L.hatT == 7 ? S(L.hat, M_PLAIN, .35f) : cloth(L.hat, fab.hat);
    pal[C_HAT2] = L.hatT == 6 ? S({.03f, .03f, .035f}, M_PLAIN, .28f) : cloth(L.hat * .75f, fab.hat);
    stamp(m, smallHead(L.hairT, L.hairT == 5 ? L.cut % 4 == 0 : L.cut % 2, L.hatT, L.capBack, L.fem, tiny), frame(fw, hu, cross(fw, hu), hd, headScale(L)), pal);

    if (L.bag == 1) {
      const float b = -.110f * bk * (tt == 5 ? 1.25f : tt == 0 ? 1.08f : 1.18f);
      m.X = frame(sf, nu, sr, ch);
      m.st = cloth(L.bagC, fab.bag);
      m.box({b - .066f, -.075f, 0}, {.074f, .190f, .134f});
    } else if (L.bag == 4) {
      m.X = frame(hf, up, hr, pv - hr * (.215f * bk) - up * .02f - hf * .02f);
      m.st = cloth(L.bagC, fab.bag);
      m.box({0, 0, 0}, {.125f, .090f, .044f});
      if (!tiny) sk.fab = fab.bag, panel(-.02f, .46f, L.bagC * .7f, .012f, [](float v) { return vec2{lerp(-.150f, .090f, (v + .02f) / .48f), .012f}; });
    } else if (L.bag) {
      m.X = mTrans(j[J_HAR]) * mQuat(qbasis(norm(flat(hf)), {0, 1, 0}));
      const float y = L.fem ? .05f : 0;
      m.st = L.bag == 2 ? S(L.bagC, M_PLAIN, .7f) : cloth(L.bagC, fab.bag);
      if (L.bag == 2) m.box({0, -.33f + y, 0}, {.138f, .148f, .055f});
      else m.box({0, -.27f, 0}, {.200f, .135f, .042f});
    }
    if ((L.wear & WR_CAMERA) && !tiny) {
      m.X = frame(sf, nu, sr, front(.20f, 0, .034f));
      m.st = S(0x1a1a1e, M_PLAIN, .45f);
      m.box({.008f, 0, 0}, {.032f, .036f, .062f});
    }
    m.X = mat4();
    m.st.param = 0;
    return;
  }

  auto patch = [&](int slot, vec3 center, vec3 right, vec3 up) {
    int id = L.outfit.logo[slot];
    if (!id) return;
    m.st = S(0xffffff,M_SIGN,.92f);
    m.quadUV(center-right-up,center+right-up,center+right+up,center-right+up,Outfits::badge[id]);
  };
  // ---- hips, legs and shoes
  const bool bare = L.skirt;
  const int detail = Q;
  float amp[Skin::ROWS];
  vec3 pc = coat ? T : L.pants;
  sk.fab = coat ? fab.top : fab.legs;
  {  // what a long coat hides has the coat's colour, so nothing dark shows through it in mid stride
    static const float V[] = {-.182f, -.165f, -.135f, -.09f, -.03f, .04f, .10f};
    for (float v : V)
      if (bare || coat || v > -.05f)
        g[n++] = ring(v, v < -.17f ? .72f : bare || coat ? 1.f : .97f, .002f, pc * (v < -.17f ? .7f : v < -.14f ? .9f : 1));
    sk.tube(g, n, sg);
  }
  if (tucked && Q) {
    sk.fab = F_LEATHER;
    Sec c[] = {ring(.004f, 1.03f, .009f, {.022f, .018f, .016f}), ring(.008f, 1.03f, .0125f, {.035f, .028f, .024f}), ring(.034f, 1.03f, .0125f, {.035f, .028f, .024f}),
               ring(.038f, 1.03f, .009f, {.022f, .018f, .016f})};
    sk.tube(c, 4, sg, 0, 0);
    m.X = frame(hf, up, hr, pv + up * .021f + hf * (torso(.02f, L.fem).y * 1.03f * bk + .0125f + L.belly * .085f * expf(-.0119f * 60)));
    m.st = S(0xb8a878, M_METAL, .3f, 0, .9f);
    m.box({0, 0, 0}, {.003f, .017f, .021f});
    m.X = mat4();
  }
  for (int q = 0; q < 2; q++) {
    vec3 hp = j[q ? J_HIPR : J_HIPL], kn = j[q ? J_KNR : J_KNL], an = j[q ? J_ANR : J_ANL], to = j[q ? J_TOER : J_TOEL], leg = norm(an - kn), f = norm(to - an),
         uf = an - j[q ? J_SOR : J_SOL];
    float ul = len(uf);
    uf = ul > .06f && ul < .105f ? uf / ul : -leg;
    uf = norm(projPlane(uf, f));
    vec3 sd = cross(f, uf);
    float b = L.baggy, w = sat((b - 1) / .55f), th = lerp(1.f, bk, .7f) * (L.fem ? 1.03f : 1.f), hip_ = .06f * L.seat;
    vec3 c = bare ? L.trim : L.pants;
    Mat mt = bare && L.trim.x == L.skin.x ? M_SKIN : M_CLOTH;
    sk.fab = bare ? (uint8_t)F_JERSEY : fab.legs;
    n = 0;
    vec3 a0 = hp - norm(kn - hp) * .05f + hf * -.004f, end = an - uf * (bare ? -.01f : lerp(.030f, .046f, w)) + f * (bare ? 0 : .012f * w);
    const bool sh_ = L.wear & WR_SHORTS;
    Fit fit;
    fit.folds = &foldsOf(FO_LEG, who + q * 2);
    if (Q) fit.crook = &foldsOf(FO_CROOK, who / 4 + q);
    fit.mirror = !q;
    fit.size = 1.45f;
    fit.sag = lerp(.004f, .016f, w);
    fit.slack = (tt == 4 ? .55f : fab.legs == F_NYLON ? 1.15f : .85f) * lerp(.75f, 1.45f, w);
    if (bare || sh_) {
      auto sec = [&](float t, float r, float fr, float kr) { l[n++] = {t, r * (L.fem ? .97f : 1), fr, kr, bare ? c : L.skin, bare ? mt : M_SKIN}; };
      if (sh_) end = an + uf * .01f;
      if (!sh_) sec(0, .075f, 1, 1);
      sec(.5f, .074f, 1.02f, 1);
      sec(.85f, .058f, 1.02f, .98f);
      sec(1.f, .0535f, 1.12f, .90f);
      if (Q) sec(1.12f, .0510f, 1.02f, 1.05f);
      sec(1.28f, .0525f, .86f, 1.30f);
      if (Q) sec(1.45f, .0490f, .88f, 1.26f);
      sec(1.65f, .0395f, .95f, 1.08f);
      sec(1.86f, .0325f, 1, 1.05f);
      sec(2, .034f, 1, 1.05f);
      limb(sk, a0, kn, end, hr, sd, l, n, Q == 2 ? 16 : Q ? 12 : 7, 1, 1);
    }
    if (!bare) {
      const float stop = sh_ ? (L.hero ? 1.16f : 1.02f) : 2;
      n = 0;
      for (const Cut &x : TROUSERS) {
        if (x.t > stop - .02f && x.t < 2) continue;
        if (x.detail > detail) continue;
        float r = lerp(x.slim, x.wide, w) * th * (1 + hip_ * smooth(.9f, .1f, x.t)), t = std::min(x.t, stop), sh = x.shade;
        if (sh_) r *= 1 + .16f * smooth(.4f, 1.1f, t), r = t == stop ? l[n - 1].r * .985f : r;
        l[n++] = {t, r, sh_ ? 1.03f : lerp(1.f, x.f, .6f + .4f * w), sh_ ? 1 : x.k, (coat && t < .7f ? T : L.pants) * sh, M_CLOTH, sh_ ? x.slack * smooth(1.05f, .65f, t) : x.slack};
      }
      if (!sh_ && L.hero && (L.shoeT == 4 || L.shoeT == 6)) end = an + uf * .043f;
      fit.hem = sh_ ? vec2{0, -.004f} : vec2{0, lerp(.006f, .015f, w)};
      if (sh_) fit.crook = nullptr;  // they end above it
      if (tt == 4 && Q) fit.press = .10f;
      Sec seat[8];
      float joins[8];
      const float hv = dot(hp - pv, up) + .05f;
      while (fit.seats < 8 && l[fit.seats].t < .5f) {
        const int i = fit.seats++;
        const float t = l[i].t, y = hv - t * .47f;
        seat[i] = ring(y, 1.01f + .05f * w * smooth(0, -.08f, y), .001f, pc);
        seat[i].a = seat[i].a * (1 + (.09f + .11f * w) * smooth(.0f, -.15f, y));  // straight from the hip into the leg
        joins[i] = smooth(.52f, .13f, t);
      }
      fit.seat = seat, fit.joins = joins, fit.side = q ? 1.f : -1.f;
      limb(sk, a0, kn, end, hr, sd, l, n, Q == 2 ? 20 : Q ? 16 : 8, 1, 2, .2f, fit);
      if (Q) {
        const float out = q ? 0 : .5f;
        if (L.stripes)
          for (float o : {-.022f, .022f}) sk.ribbon(2, n - 1, out + o, out + o, .008f, .008f, L.trim);
        else if (!coat && fab.legs != F_WOOL)
          sk.ribbon(2, n - 1, out, out, .0024f, .0024f, L.pants * .66f, .004f);  // side seam
        if (L.hero && L.outfit.style[1] == 2) {  // cargo pocket, bulging at the sides, with its flap
          sk.strip(.185f, .325f, 6, L.pants * .94f, [&](float v, float x) {
            const float e = std::min(std::min(x, 1 - x) * 6, (.325f - v) * 40);
            return vec4{v, out + (x - .5f) * (.235f + .15f * v), e < .5f ? -.002f : e < 1.5f ? .017f : .021f, e < .5f ? .5f : e < 1.5f ? .85f : 1.f};
          }, .2f);
          sk.flap(.176f, .222f, out - .137f, out + .137f, .026f, L.pants, 0, .55f);
        }
        if (Q == 2 && !coat && (fab.legs & 15) == F_DENIM) sk.flap(.135f, .045f, q ? .665f : .705f, q ? .795f : .835f, .0048f, L.pants * .96f, 0, .62f);
      }
    }
    if (L.hero) {
      bool cargo = L.outfit.style[1] == 2;
      if (cargo || L.outfit.logo[1]) {
        vec3 u = norm(hp-kn), side = norm(projPlane(hr,u))*(q?1.f:-1.f), across = cross(u,side);
        m.X = frame(across,u,side,lerp(hp,kn,cargo?.60f:.43f)+side*(.077f+.014f*w));
        float depth = cargo ? .022f : .007f;
        if (!cargo) {
          m.st = cloth(L.pants*.88f,fab.legs);
          m.roundBox({}, {.061f,.069f,depth},.006f);
          m.st = cloth(L.pants*1.1f,fab.legs);
          m.box({0,.048f,depth},{.062f,.018f,.004f});
        }
        patch(1,{0,-.011f,depth+.002f},{.038f,0,0},{0,.026f,0});
        m.X = mat4();
      }
      m.X = frame(f,uf,sd,an);
      float edge = L.shoeT == 3 || L.shoeT == 5 ? .048f : .052f;
      patch(2,{.12f,-.047f,q?edge:-edge},{q?.023f:-.023f,0,0},{0,.014f,0});
      m.X = mat4();
    }
    Finish pal[C_N];
    pal[C_SHOE] = cloth(L.shoe, fab.shoe);
    pal[C_SOLE] = S(L.sole, M_PLAIN, .7f);
    pal[C_TRIM] = cloth(L.trim, fab.shoe);
    pal[C_LACE] = cloth(L.shoe * .8f, F_CANVAS);
    pal[C_WHITE] = cloth(rgb(0xd6d1c4), F_CANVAS);
    stamp(m, shoeMesh(L.shoeT, Q), frame(f, uf, sd, an, L.fem ? .90f : 1), pal);
  }
  const Folds &hang = foldsOf(FO_BODY, who / 16);
  if (L.skirt) {
    sk.fab = fab.legs;
    sk.around = 1.05f;
    n = 0;
    g[n++] = ring(.10f, .97f, 0, T * .8f);
    g[n++] = ring(.02f, .95f, 0, L.pants);
    g[n++] = ring(-.06f, .98f, 0, L.pants);
    for (float t : {.30f, .50f, .72f, .92f, 1.08f, 1.12f})
      if (Q || (t != .50f && t != 1.08f)) g[n++] = drape(t * (1 - .30f * lift), .083f + .026f * t, L.pants * (t > 1.1f ? .8f : 1));  // rides up when she sits down
    sk.lap = Q ? n : n - 2;  // the waist stays under the top
    sk.ease = Q ? n - 3 : 0;
    sk.ll = .42f;
    std::reverse(g, g + n);  // from the hem up, like everything on the trunk
    if (Q) {
      for (int i = 0; i < n; i++) amp[i] = 1.1f * smooth(-.12f, -.26f, g[i].v);
      sk.shape(g, n, sg + 4);
      sk.hang(hang, g, amp);
      const vec2 *o = Skin::circle(sg + 4, false);
      for (int i = 0; i <= sg + 4; i++)
        for (int k = 0; k < 2; k++) sk.P[k * (sg + 5) + i] -= up * (.010f * (o[i].x * lean.x + .6f * o[i].y * lean.y));
      sk.finish(g, 3, 1);
    } else
      sk.tube(g, n, sg + 2, 3, 1);
    sk.lap = sk.ease = 0;
    sk.lr += .014f;  // the top hangs outside it
  }

  // ---- torso
  sk.fab = fab.top;
  static const float VT[] = {-.170f, -.125f, -.085f, -.045f, -.010f, .025f, .060f, .095f, .130f, .170f, .215f, .265f, .315f, .360f, .400f, .430f, .453f, .472f, .490f, .508f},
                     VN[] = {-.170f, -.125f, -.075f, -.030f, .015f, .060f, .105f, .155f, .215f, .280f, .345f, .400f, .435f, .465f, .488f, .508f},
                     VS[] = {-.13f, -.06f, .03f, .12f, .22f, .32f, .40f, .445f, .480f, .508f};
  const float *V = Q == 2 ? VT : Q ? VN : VS;
  const int nv = Q == 2 ? std::size(VT) : Q ? std::size(VN) : std::size(VS), ts = Q == 2 ? 26 : Q ? 20 : sg + 2;
  n = 0;
  if (coat) {
    for (float t : {.98f, .84f, .66f, .46f, .30f})
      if (Q || t == .98f || t == .46f) g[n++] = drape(t, .106f * lerp(1.f, bk, .8f) + .016f * t, T * (t > .9f ? .85f : 1));
  }
  if (tt == 5) {
    const int K = 8;
    for (int i = 0; i <= K; i++) {
      float v = lerp(-.045f, .455f, (float)i / K);
      g[n++] = over(ring(v, lo, i && i < K ? .010f : .004f, T * .80f), v);
      if (i < K && Q)
        for (float o : {.28f, .72f}) g[n++] = over(ring(v + .0625f * o, lo, ex, T * (o < .5f ? .97f : 1.04f)), v + .0625f * o);
      else if (i < K)
        g[n++] = over(ring(v + .034f, lo, ex, T * 1.06f), v + .034f);
    }
    g[n++] = ring(.482f, 1.1f, .022f, T);
    g[n++] = ring(.515f, 1.15f, .024f, T);
    g[n++] = ring(.542f, 1.12f, .017f, T * .9f);
  } else {
    if (ribbed && Q) {
      g[n++] = over(ring(hem - .014f, 1.03f, .004f, dk * .9f), hem);
      g[n++] = over(ring(hem + .026f, 1.03f, .004f, dk), hem + .03f);
    }  // ribbed waistband
    for (int i = 0; i < nv; i++) {
      float v = std::max(V[i], hem);
      if (i + 1 < nv && V[i + 1] <= hem + .010f) continue;
      if (ribbed && Q && v < hem + .030f) continue;
      float r = ex;
      if (tt == 0) r += (.010f - .012f * lift) * smooth(.10f, -.10f, v);
      if (ribbed) r += (L.wear & WR_VEST ? .008f : .022f) * expf(-(v - hem - .060f) * (v - hem - .060f) * 330);  // slack that falls over the band
      if (L.skirt && tt == 0) r += .012f * smooth(.07f, -.01f, v);
      if (tt == 4) r += .014f * smooth(.02f, -.17f, v);
      if (tucked) r += .010f * expf(-(v - .062f) * (v - .062f) * 900) - .018f * (v < .035f);
      if ((L.wear & WR_BELT) && v > -.03f && v < .05f) r -= .005f;
      if (v > .46f) r *= .45f;
      g[n++] = over(ring(v, v > .46f ? lerp(lo, 1.f, .7f) : lo, r, v > (coat ? .48f : .495f) && lapels ? shirt : v > .48f && tt == 2 && L.open ? L.top2 : !Q && (L.wear & WR_VEST) && v > -.05f && v < .46f ? vec3{.80f, .27f, .03f} : T * (v < hem + .01f && !coat ? .84f : 1)), v);
    }
    if ((tt == 2 || coat || tt == 6) && !folded) {
      g[n++] = ring(.535f, 1.16f, .008f, T * .95f);
      g[n++] = ring(.548f, 1.10f, .003f, T * .8f);
    }  // stand-up collar
  }
  sk.lap = Q && !tucked ? 6 + coat : coat || L.skirt ? 3 : 0;
  sk.ease = !Q ? 0 : coat ? 9 : tt == 4 || L.skirt ? 5 : 0;
  sk.ll = coat ? .42f : .24f;
  {
    const float loose = (tt == 0 ? 1.f + .35f * (L.baggy > 1.3f) : tt == 1 ? 1.25f : tt == 4 ? .45f : tt == 5 ? .8f : coat ? .8f : .95f) * (L.wear & WR_VEST ? .4f : 1);
    for (int i = 0; i < n; i++) {
      const float v = g[i].v;
      amp[i] = loose * (tucked && v < .035f ? 0 : 1) * smooth(.485f, .44f, v) * (ribbed ? smooth(hem + .02f, hem + .06f, v) : 1) * ((L.wear & WR_BELT) && v > -.03f && v < .05f ? .3f : 1);
    }
    sk.shape(g, n, ts);
    sk.hang(hang, g, amp, who & 8);
    if (Q && lift > .02f && tt != 5) {
      for (int i = 0; i < n; i++) amp[i] *= lift * 2.2f;
      sk.hang(foldsOf(FO_LAP, who / 64), g, amp, who & 16);
    }
    const vec2 *o = Skin::circle(ts, false);
    for (int i = 0; Q && i <= ts; i++) {
      if (tt == 5)  // down never fills its channels evenly
        for (int k = 0; k < n - 3; k++) {
          const float h = k % 3 ? .0040f * (((who + i % ts * 7 + k * 5) * 2654435761u >> 24) / 127.5f - 1) : 0;
          sk.H[k * (ts + 1) + i] += h * .6f;
          sk.P[k * (ts + 1) + i] += (sk.P[k * (ts + 1) + i] - g[k].c) * (h * 6);
        }
      else if (!ribbed)  // no hem is level
        for (int k = 0; k < (coat ? 2 : 3); k++) sk.P[k * (ts + 1) + i] -= up * ((k == 2 ? .5f : 1) * (coat ? .014f : .010f) * (o[i].x * lean.x + o[i].y * lean.y));
    }
    const size_t at = m.out->v.size();
    sk.finish(g, ribbed ? 1 : coat ? 3 : 2, 1);
    if (Q && (lapels || (tt == 2 && L.open)) && !(L.wear & WR_SCARF))  // the shirt shows in the opening only, not on the shoulders
      for (int k = 0; k < n * (ts + 1); k++)
        if (g[k / (ts + 1)].v > .48f && fabsf((float)(k % (ts + 1)) / ts - .25f) > .03f) {
          uint8_t *c = m.out->v[at + k].c;
          c[0] = MB::b8(T.x), c[1] = MB::b8(T.y), c[2] = MB::b8(T.z);
        }
  }
  sk.lap = sk.ease = 0;
  const float bot = sk.V[0], top_ = sk.V[n - 1];
  if (L.wear & WR_APRON) {
    Sec c[] = {drape(.30f, .152f, L.trim), drape(.74f, .134f, L.trim)};
    sk.fab = F_CANVAS;
    sk.apron(.33f, c, 2, L.trim);
    sk.fab = fab.top;
  }
  if ((L.wear & WR_VEST) && Q) {  // a second skin that follows every fold of what is under it, open at the front
    const vec3 tape{.62f, .64f, .62f};
    const float over_ = L.wear & (WR_BELT | WR_POUCH) ? .006f : .010f;  // drawn in by the belt
    auto off = [&](float v, float u) {
      const float arm = fabsf(cosf(u * TAU));
      return lerp(.011f, over_, smooth(.12f, .04f, v)) - .030f * smooth(.95f, 1, arm) * smooth(.36f, .42f, v) - .005f * smooth(.38f, .43f, v);
    };
    sk.fab = F_NYLON;
    sk.strip(-.050f, .452f, Q == 2 ? 26 : 20, vec3{.80f, .27f, .03f}, [&](float v, float x) {
      const float u = .254f + x * .992f;
      return vec4{v, u, off(v, u), v < -.045f || v > .45f || x == 0 || x == 1 ? .75f : 1.f};
    }, .2f);
    for (float o : {-1.f, 1.f})
      sk.strip(-.046f, .448f, 1, tape, [&](float v, float x) {
        const float u = .25f + o * (.094f - .010f * smooth(.1f, .44f, v)) + (x - .5f) * .034f;
        return vec4{v, u, off(v, u) + .004f, 1};
      });
    if (!(L.wear & WR_BELT))
      sk.sew(1, ts, tape, [&](float y, float x) { return vec4{.055f + .035f * y, .254f + x * .992f, .0145f, 1}; });
    sk.fab = fab.top;
  }
  if ((L.wear & (WR_BELT | WR_POUCH)) && Q) {
    const float v0 = L.wear & WR_VEST ? -.002f : L.wear & WR_BELT ? -.008f : .012f, v1 = L.wear & WR_VEST ? .038f : L.wear & WR_BELT ? .040f : .036f;
    sk.fab = F_LEATHER;
    sk.strip(v0, v1, ts, {.030f, .029f, .032f}, [&](float v, float x) { return vec4{v, x, .014f, v > v1 - .001f || v < v0 + .001f ? .7f : 1.f}; });
    sk.fab = fab.top;
  }
  if (L.hero && L.outfit.logo[0]) {
    int id = L.outfit.logo[0];
    const float lo_ = id == 7 && !tt ? .25f : tt == 5 ? .13f : .10f, hi_ = tt == 5 ? .36f : id == 7 && !tt ? .385f : .325f;
    sk.print(lo_, hi_, .635f, .865f, Outfits::badge[id]);
    if (id != 7 && tt <= 1) sk.print(.10f, .325f, .14f, .36f, Outfits::badge[id]);
  }
  // Round the neck: a point at height v and angle a (front PI / 2), ex off the body
  const float nb = lerp(1.f, bk, .4f);
  auto nape = [&](float v, float a, float ex_) {
    const vec3 w = torso(v, L.fem);
    const float c = cosf(a), s = sinf(a), b_ = v > .44f ? nb : bk, lo_ = v > .47f ? 1 : lo;
    return ch + nu * (v - .36f) + sr * (c * (w.x * b_ * lo_ + ex_)) + sf * (s * ((s > 0 ? w.y : w.z) * b_ * lo_ + ex_));
  };
  // Collar that stands up round the neck, folds over and lies on the shoulders with a point on either side; gap: how far apart they are, spread: how far they point outwards, both as angles
  auto collar = [&](vec3 col, float stand, float fall, float point, float gap, float ex_, float spread) {
    const int K = Q == 2 ? 18 : 12, w = K + 1;
    static thread_local vec3 p[5 * 19];
    static thread_local float sh[5 * 19];
    for (int i = 0; i <= K; i++) {
      const float x = 2.f * i / K - 1, a = -PI / 2 + x * (PI - gap), f = smooth(.40f, 1, fabsf(x)), o = x < 0 ? 1.f : -1.f, up_ = stand * (1 - .30f * f), v = .507f - .020f * f,
                  dn = fall * (1 - .15f * f) + point * f * f * f, out = a + o * spread * f * f;
      p[i] = nape(v, a, ex_ - .004f);
      p[w + i] = nape(v + up_, a, ex_ + .001f);
      p[2 * w + i] = nape(v + up_ + .002f, a, ex_ + .0075f);
      p[3 * w + i] = nape(v - dn * .30f, lerp(a, out, .4f), ex_ + .015f);
      p[4 * w + i] = nape(v - dn, out, ex_ + .017f);
      sh[i] = .5f, sh[w + i] = .8f, sh[2 * w + i] = 1.03f, sh[3 * w + i] = 1, sh[4 * w + i] = .74f;
    }
    sk.grid(p, sh, 4, K, ch + nu * .13f, {.42f, .09f}, col);
  };
  // Shirt or sweater in the opening of a jacket: a strip down the front from v1 to v0, half its width at every height from the edge function
  auto inner = [&](float v0, float v1, vec3 col, const auto &edge) {
    sk.strip(v0, v1, 4, col, [&](float v, float x) {
      return vec4{v, .25f + (x - .5f) * 2 * (edge(v) + .012f), .0045f, .92f + .08f * hump(x - .5f, .42f)};
    });
  };
  // The edge of a jacket front: cloth with some thickness, standing a little off what is under it
  auto front_ = [&](float v0, float v1, vec3 col, const auto &edge, float o) {
    sk.strip(v0, v1, 3, col, [&](float v, float x) {
      const float e = edge(v);
      static const float A[] = {-.001f, .001f, .014f, .050f}, Z[] = {-.001f, .012f, .0125f, -.003f}, H[] = {.45f, .92f, 1.02f, 1};
      const int i = (int)(x * 3 + .5f);
      return vec4{v, .25f + o * (e + A[i]), Z[i], H[i]};
    });
  };
  // Lapels: turned out from the opening, widest below the notch, the collar above it
  auto lapel = [&](float v0, vec3 col, const auto &edge, float width) {
    for (float o : {-1.f, 1.f})
      sk.strip(v0, .478f, 3, col, [&](float v, float x) {
        const float y = (v - v0) / (.478f - v0), z = y < .05f ? .10f : y < .80f ? lerp(.22f, 1.f, y / .80f) : lerp(.62f, .74f, (y - .80f) / .20f);
        static const float Z[] = {.006f, .0135f, .010f, .0075f}, H[] = {.62f, 1.02f, 1, .74f}, A[] = {0, .10f, .55f, 1};
        const int i = (int)(x * 3 + .5f);
        return vec4{v + (i == 3 && y > .6f && y < .8f ? .010f : 0), .25f + o * (edge(v) + width * z * A[i]), Z[i], H[i]};
      });
  };
  auto welts = [&] {  // slanting pockets at the sides
    for (float o : {-1.f, 1.f})
      sk.strip(-.01f, .11f, 2, T, [&](float v, float x) {
        static const float Z[] = {-.002f, .0080f, -.003f}, H[] = {.50f, 1, 1};
        const int i = (int)(x * 2 + .5f);
        return vec4{v, .25f + o * (lerp(.180f, .140f, (v + .01f) / .12f) + i * .016f), Z[i], H[i]};
      });
  };
  auto tie = [&](float v0) {
    sk.fab = F_JERSEY;
    sk.strip(v0, .470f, 4, L.trim, [&](float v, float x) {
      static const float Z[] = {.009f, .014f, .016f, .014f, .009f};
      const float y = (v - v0) / (.470f - v0);
      return vec4{v, .25f + (x - .5f) * lerp(.066f, .026f, y) * std::min(1.f, .12f + (v - v0) / .034f), Z[(int)(x * 4 + .5f)], x < .1f || x > .9f ? .75f : 1};
    });
    sk.sew(2, 2, L.trim, [&](float y, float x) { return vec4{lerp(.466f, .507f, y), .25f + (x - .5f) * lerp(.030f, .050f, y), x == .5f ? .024f : .014f, x == .5f ? 1.f : .8f}; });
    sk.fab = fab.top;
  };
  if (Q) {
    const vec3 zip{.30f, .30f, .31f};
    auto zipped = [&](float v0, float v1) {
      sk.strip(v0, v1, 4, T, [&](float v, float x) {
        static const float A[] = {-.020f, -.0085f, 0, .0085f, .020f}, Z[] = {-.003f, .0068f, .0012f, .0068f, -.003f}, H[] = {1, 1, .42f, 1, 1};
        const int i = (int)(x * 4 + .5f);
        return vec4{v, .25f + A[i], Z[i], H[i]};
      });
      const uint8_t f = sk.fab;
      sk.fab = F_CANVAS;
      sk.strip(v0, v1, 1, zip, [&](float v, float x) { return vec4{v, .25f + (x - .5f) * .0058f, .0070f, 1}; });
      sk.fab = f;
    };
    if (tt == 0 && !tucked) {
      sk.sew(1, ts, dk, [&](float y, float x) { return vec4{hem + (y < .5f ? .017f : .020f), x, .0040f, .72f}; });  // stitching along the hem
    } else if (tucked) {
      sk.strip(.03f, .49f, 2, T, [&](float v, float x) { return vec4{v, .25f + (x - .5f) * .040f, x == .5f ? .0050f : -.002f, x == .5f ? 1.f : .74f}; });
      for (float v : {.10f, .19f, .28f}) sk.stud(v, .25f, .0055f, T * .9f, .009f);
      tie(.045f);
      collar(T, .034f, .012f, .024f, .13f, .002f, .04f);
    } else if (tt == 4 || (coat && folded)) {
      const float vb = tt == 4 ? .15f : L.open ? -.05f : .27f, half = tt == 4 ? .062f : .055f;
      auto edge = [=](float v) { return v < vb ? .0f : half * powf(sat((v - vb) / (.47f - vb)), .8f); };
      auto ajar = [=](float v) { return .020f + .030f * smooth(vb, .30f, v) + .022f * smooth(.10f, -.35f, v); };
      sk.fab = F_CANVAS;
      if (coat && L.open) inner(-.42f, .508f, shirt, ajar);
      else inner(vb, .508f, shirt, edge);
      if (tt == 4) {
        tie(vb - .005f);
        sk.fab = F_CANVAS;
        collar(shirt, .036f, .010f, .014f, .15f, -.012f, .06f);
      }
      sk.fab = fab.top;
      if (coat && L.open) {
        for (float o : {-1.f, 1.f}) front_(-.42f, .47f, T, ajar, o);
        lapel(.20f, T * .95f, ajar, .075f);
      } else {
        sk.strip(bot, vb + .01f, 2, T, [&](float v, float x) {  // one side buttoned over the other
          static const float Z[] = {-.003f, .0085f, -.004f}, H[] = {.55f, 1, 1};
          const int i = (int)(x * 2 + .5f);
          return vec4{v, .25f + (coat ? .024f : .012f) + .020f * smooth(-.02f, -.17f, v) * !coat - .022f * i * (i > 1 ? 1.4f : .15f), Z[i], H[i]};
        });
        if (coat)
          for (float v : {.22f, .09f, -.05f, -.19f}) sk.stud(v, .235f, .012f, T * .35f, .010f);
        else
          for (float v : {.125f, .02f}) sk.stud(v, .247f, .009f, T * .35f, .009f);
        lapel(vb - .01f, T * .95f, edge, tt == 4 ? .080f : .090f);
      }
      if (!(L.wear & WR_SCARF)) collar(T * .97f, coat ? .040f : .028f, coat ? .030f : .022f, .003f, coat ? .70f : .66f, coat ? .010f : .006f, .07f);
      const float pv_ = coat ? -.040f : -.045f;
      for (float o : {-1.f, 1.f}) sk.flap(pv_ - .045f, pv_, .25f + o * .085f, .25f + o * .205f, .0065f, T * .97f, 0, .55f);
      if (tt == 4) sk.flap(.305f, .327f, .345f, .425f, .0045f, T * .97f, .006f, .6f);
    } else if (tt == 2 && L.open) {
      const float swing = .012f * lean.x;
      auto edge = [=](float v) { return .034f + .012f * smooth(.10f, -.12f, v) + .030f * smooth(.28f, .47f, v); };
      auto left = [=](float v) { return edge(v) + swing * smooth(.25f, -.10f, v); };
      auto right = [=](float v) { return edge(v) - swing * smooth(.25f, -.10f, v); };
      sk.fab = F_JERSEY;
      inner(bot + .004f, .508f, L.top2, [=](float v) { return edge(v) + fabsf(swing); });
      sk.fab = fab.top;
      front_(bot, .49f, T, left, 1.f);
      front_(bot, .49f, T, right, -1.f);
      for (float o : {-1.f, 1.f}) sk.flap(.255f, .285f, .25f + o * .080f, .25f + o * .165f, .0055f, T * .86f, 0, .55f);
      welts();
      collar(T * .97f, .036f, .024f, .014f, .55f, .012f, .34f);
    } else if (tt != 1) {
      const bool chef = (L.wear & WR_APRON) && std::min(T.x, T.z) > .40f;
      if (coat || chef)
        sk.strip(bot, top_ - .006f, 2, T, [&](float v, float x) {  // buttoned up to the chin
          static const float Z[] = {-.003f, .0085f, -.004f}, H[] = {.55f, 1, 1};
          const int i = (int)(x * 2 + .5f);
          return vec4{v, .274f - .022f * i * (i > 1 ? 1.4f : .15f), Z[i] * (chef ? .5f : 1), H[i]};
        });
      else
        zipped(bot + .004f, folded ? .49f : top_ - .006f);
      if (folded) collar(T, .036f, .020f, .014f, .20f, .006f, .25f);
      if (chef)
        for (float v : {.37f, .42f, .47f})
          for (float o : {-1.f, 1.f}) sk.stud(v, .25f + o * .055f, .008f, T * .85f, .0045f);
      if ((tt == 2 && !chef) || tt == 6)
        welts();
      if (L.wear & WR_BELT)
        for (float o : {-1.f, 1.f}) sk.flap(.285f, .312f, .25f + o * .070f, .25f + o * .170f, .0055f, T * .96f, 0, .55f);
      if (coat)
        for (float o : {-1.f, 1.f}) sk.flap(-.085f, -.040f, .25f + o * .085f, .25f + o * .205f, .0065f, T * .97f, 0, .55f);
    } else if (!(L.wear & WR_VEST)) {  // the pocket across the front of a hoodie, open at both sides
      sk.strip(-.030f, .105f, 6, T, [&](float v, float x) {
        static const float A[] = {0, .03f, .20f, .5f, .80f, .97f, 1}, Z[] = {.004f, .012f, .013f, .012f, .013f, .012f, .004f};
        const int i = (int)(x * 6 + .5f);
        const float y = (v + .030f) / .135f, hw = lerp(.125f, .070f, smooth(.15f, 1, y));
        const bool e = i == 0 || i == 6, hi_ = y > .9f || y < .1f;
        return vec4{v, .25f + (A[i] - .5f) * 2 * hw, hi_ ? .006f : Z[i], hi_ ? .72f : e ? .45f : 1};
      });
    }
    if ((L.wear & WR_SCARF) && Q) {  // the ends of the scarf, one longer than the other
      sk.fab = F_KNIT;
      const float o = who & 32 ? 1.f : -1.f;
      for (int e = 0; e < 2; e++)
        sk.strip(e ? .20f : .06f, .475f, 4, L.top2, [&](float v, float x) {
          static const float Z[] = {.004f, .015f, .010f, .017f, .004f}, H[] = {.62f, 1, .82f, 1, .62f};
          const int i = (int)(x * 4 + .5f);
          const float y = (v - (e ? .20f : .06f)) / (e ? .275f : .415f), hw = lerp(.040f, .028f, y);
          return vec4{v, .25f + o * ((e ? -.030f : .030f) + .012f * sinf(y * 5 + e * 2)) + (x - .5f) * 2 * hw, (y < .05f ? .5f : 1) * Z[i] + (e ? .004f : .012f), H[i] * (y < .05f ? .8f : 1)};
        });
      sk.fab = fab.top;
    }
  }
  if (!Q) {  // from farther off: what shows between the lapels, tapes, scarf and buttons, each a strip as wide as one side of the tube at most
    const auto band = [&](float v0, float v1, vec3 col, float mid, float lift_, const auto &half, int nx = 1) {
      sk.strip(v0, v1, nx, col, [&](float v, float x) { return vec4{v, mid + (x - .5f) * 2 * half(v), lift_, 1}; });
    };
    const bool open_ = L.open && (tt == 2 || coat);
    if (!(L.wear & WR_SCARF) && (lapels || open_)) {
      const float low = open_ ? (coat ? -.30f : bot + .01f) : tt == 4 ? .15f : .27f;
      sk.fab = F_CANVAS;
      band(low, .49f, shirt, .25f, open_ && coat ? .014f : .006f, [=](float v) { return open_ ? .030f + .018f * smooth(.25f, .46f, v) : .048f * powf(sat((v - low) / (.46f - low)), .8f); }, 1 + (open_ && coat));
      if (tt == 4) band(low, .480f, L.trim, .25f, .010f, [](float) { return .0125f; });
      sk.fab = fab.top;
      if (!open_ || coat)  // the edge of a lapel, turned to the light
        for (float o : {-1.f, 1.f})
          sk.strip(low, .47f, 1, T, [&](float v, float x) {
            const float y = (v - low) / (.47f - low);
            return vec4{v, .25f + o * (.048f * powf(sat(y), .8f) + (x > .5f ? .004f + .055f * smooth(0, .75f, y) : -.004f)), x > .5f ? .004f : .013f, x > .5f ? .70f : 1.12f};
          });
    }
    else if (tt == 2 || tt > 4)  // zip
      band(bot + .004f, top_ - .01f, T * .55f + vec3{.06f, .06f, .06f}, .25f, .004f, [](float) { return .0045f; });
    if (tucked) {
      const Sec e[] = {ring(.004f, 1.03f, .0125f, {.035f, .028f, .024f}), ring(.036f, 1.03f, .0125f, {.035f, .028f, .024f})};
      hoops(m, e, 2, ts, cloth(e[0].col, F_LEATHER));
    }
    if (tucked) band(.05f, .48f, L.trim, .25f, .006f, [](float v) { return lerp(.017f, .010f, sat(v * 2)); });
    if (L.wear & WR_VEST)
      for (float o : {-.075f, .075f}) band(-.045f, .445f, {.62f, .64f, .62f}, .25f + o, .008f, [](float) { return .017f; });
    if (L.wear & WR_SCARF) {
      const float o = who & 32 ? .030f : -.030f;
      sk.fab = F_KNIT;
      band(.06f, .47f, L.top2, .25f + o * .6f, .012f, [](float v) { return lerp(.034f, .024f, v * 2); });
      band(.20f, .47f, L.top2 * .85f, .25f - o * .8f, .009f, [](float v) { return lerp(.034f, .024f, v * 2); });
      sk.fab = fab.top;
      Sec e[] = {ring(.490f, 1, .024f, L.top2 * .72f), ring(.490f, 1, .050f, L.top2 * .95f), ring(.495f, 1, .036f, L.top2 * .72f), ring(.512f, 1, .036f, L.top2), ring(.548f, 1, .012f, L.top2 * .8f)};
      e[0].c -= nu * .036f, e[1].c -= nu * .016f;
      hoops(m, e, 5, 10, cloth(L.top2, F_KNIT, .3f));
    }
    if (L.wear & WR_BRASS)
      for (float v : {.02f, .11f, .20f, .29f})
        for (float o : {-1.f, 1.f}) sk.stud(v, .25f + o * (.040f + .06f * v), .011f, rgb(0xd2aa48));
    if (L.wear & WR_BADGE) sk.stud(.365f, .325f, .020f, rgb(0xd2aa48));
    if (L.wear & (WR_BELT | WR_POUCH)) {
      const float v0 = L.wear & WR_BELT ? -.004f : .012f, up_ = L.wear & WR_VEST ? .004f : 0;
      const Sec e[] = {ring(v0 + up_, lo, ex + .006f, {.030f, .029f, .032f}), ring(.038f + up_, lo, ex + .006f, {.030f, .029f, .032f})};
      hoops(m, e, 2, ts, cloth(e[0].col, F_LEATHER));
    }
  }
  vec3 lens;  // where the camera hangs
  if (L.wear & WR_CAMERA) {
    static const vec2 neck[] = {{.215f, .205f}, {.30f, .190f}, {.39f, .165f}, {.445f, .135f}, {.480f, .095f}, {.500f, .015f}, {.505f, -.120f}, {.505f, -.250f}};
    sk.fab = F_CANVAS;
    for (bool left : {false, true}) sk.strap(neck, std::size(neck), Q ? .006f : .008f, {.03f, .03f, .035f}, left, folded ? .017f : .012f);
    lens = sk.at(sk.row(.20f), .25f, lens);
    sk.fab = fab.top;
  }
  if (L.bag == 1 || L.bag == 4) {  // straps lie on whatever is worn
    static const vec2 pack[] = {{.41f, -.135f}, {.455f, -.105f}, {.478f, -.035f}, {.476f, .050f}, {.450f, .110f}, {.40f, .138f}, {.31f, .130f}, {.21f, .090f}, {.14f, .020f}, {.10f, -.070f}},
                      sling[] = {{-.02f, .600f}, {.08f, .640f}, {.20f, .710f}, {.33f, .800f}, {.43f, .890f}, {.476f, .960f}, {.478f, 1.040f}, {.43f, 1.110f}, {.33f, 1.190f}, {.20f, 1.285f}, {.08f, 1.370f}, {-.02f, 1.410f}};
    sk.fab = fab.bag;
    if (L.bag == 1)
      for (bool left : {false, true}) sk.strap(pack, std::size(pack), .021f, L.bagC * .8f, left);
    else
      sk.strap(sling, std::size(sling), .012f, L.bagC * .7f, false);
    sk.fab = fab.top;
  }
  if (Q && ((tt == 0 && !tucked) || (tt == 2 && L.open))) {  // the ribbed neck of a T-shirt
    const vec3 c_ = tt ? L.top2 * .92f : dk;
    const float lo_ = tt ? 1 : 1.06f;
    Sec c[] = {ring(.496f, lo_, .0065f, c_ * .75f), ring(.501f, lo_, .0085f, c_), ring(.514f, lo_, .0068f, c_), ring(.519f, .80f, .001f, c_ * .65f)};
    sk.fab = F_JERSEY;
    sk.tube(c, 4, ts, 0, 0);
  }
  if (tt == 1 && L.hatT != 5) {  // the hood lies on the shoulders and hangs down the back
    const int K = Q == 2 ? 24 : Q ? 16 : 10, w = K + 1;
    static thread_local vec3 p[7 * 25];
    static thread_local float sh[7 * 25];
    const float wide = L.fem ? .85f : 1;
    for (int i = 0; i <= K; i++) {
      const float x = 2.f * i / K - 1, a = -PI / 2 + x * (PI - .10f), fr = smooth(.50f, 1, fabsf(x)), bk_ = smooth(.62f, .05f, fabsf(x)), wv = wander(x * 7 + who % 7) * (1 - fr);
      const float v = .500f - .034f * fr;
      const float mid = bk_ * bk_;
      p[i] = nape(v - .004f, a, .002f);
      p[w + i] = nape(v + .016f + .024f * bk_ - .006f * fr, a, .008f + .010f * bk_);
      p[2 * w + i] = nape(v + .014f + .022f * bk_ - .010f * fr + .003f * wv, a, (.024f + .022f * bk_ - .012f * fr) * wide);
      p[3 * w + i] = nape(v - .010f - .006f * bk_ - .012f * mid, a, (.036f + .030f * bk_ - .022f * fr + .005f * wv) * wide);
      p[4 * w + i] = nape(v - .024f - .024f * bk_ - .024f * mid, a, (.026f + .018f * bk_ - .015f * fr - .006f * wv) * wide);
      p[5 * w + i] = nape(v - .036f - .036f * bk_ - .070f * mid, a, (.024f + .012f * bk_ + .022f * mid - .014f * fr + .005f * wv) * wide);
      p[6 * w + i] = nape(v - .042f - .042f * bk_ - .098f * mid, a, -.002f);
      const float cr = 1 + .06f * wv, seam = fabsf(x) < .02f ? .70f : 1;
      sh[i] = .45f, sh[w + i] = .72f * seam, sh[2 * w + i] = 1.03f * cr * seam, sh[3 * w + i] = cr * seam, sh[4 * w + i] = .74f * seam, sh[5 * w + i] = .97f * seam, sh[6 * w + i] = .55f;
    }
    sk.grid(p, sh, 6, K, ch + nu * .10f, {.55f, .22f}, T, .35f);
    if (Q)
      for (float o : {-1.f, 1.f}) {
        const float a = .25f - o * (.026f + .004f * lean.y);
        vec3 n0, n1, n2, p0 = sk.at(sk.row(.470f), a, n0), p1 = sk.at(sk.row(.38f), a - o * .003f, n1), p2 = sk.at(sk.row(.285f + .02f * o * lean.x), a - o * .002f, n2);
        m.st = cloth(rgb(0xc8c4b8), F_CANVAS, 0);
        m.cyl(p0 + n0 * .016f, p1 + n1 * .006f, .0028f, .0028f, 5, false);
        m.cyl(p1 + n1 * .006f, p2 + n2 * .006f, .0028f, .0030f, 5);
      }
  }

  // ---- arms and hands
  vec3 slv = tt == 0 && !tucked ? (L.longS ? L.top2 : L.skin) : T;
  if (L.hero && tt == 2) slv = L.top2;
  Mat sm = tt == 0 && !L.longS ? M_SKIN : M_CLOTH;
  const float am = lerp(1.f, bk, .6f) * (L.fem ? .88f : 1.f),
              wide = tt == 0 ? (tucked ? 1.05f : L.longS ? .96f : .97f) : tt == 5 ? 1.30f : ribbed ? 1.13f : tt == 4 ? 1.04f : tt == 2 ? 1.08f : 1.12f;
  Finish pal[C_N];
  pal[C_SKIN] = flesh(L.skin);
  for (int q = 0; q < 2; q++) {
    const float o = q ? 1.f : -1.f, out = q ? 0.f : .5f;
    vec3 sh = j[q ? J_SHR : J_SHL] - nu * .020f, el = j[q ? J_ELR : J_ELL], ha = j[q ? J_HAR : J_HAL], a0 = sh - sr * (o * .040f);
    vec3 fd = norm(ha - el);
    // Sleeves turn with the arm by the shortest way from where it hangs, forwards and a little out, so that nothing in them jumps. Only an arm thrown up behind the back is far from that.
    const vec3 rest = norm(sf * .50f + sr * (o * .35f) - nu * .79f), side = turned(norm(projPlane(sr, rest)), rest, norm(el - a0));
    const bool cuff = sm == M_CLOTH, knit = ribbed || (tt == 0 && !tucked) || (L.hero && tt == 2) || tt == 5, tee = tt == 0 && !tucked;
    Fit fit;
    fit.bone = .275f;
    if (cuff) fit.folds = &foldsOf(FO_SLEEVE, who / 2 + q * 2);
    if (Q && cuff) fit.crook = &foldsOf(FO_CROOK, who / 8 + q + 1);
    fit.mirror = !q;
    fit.slack = tt == 4 ? .75f : tt == 5 ? .5f : tt == 1 ? 1.25f : 1.05f;
    fit.sag = tt == 4 || tt == 0 ? .003f : tt == 5 ? .004f : .008f;
    // Raised, a sleeve opens towards the armhole and draws the cloth up from the armpit with it.
    Sec hole[6];
    float joins[6];
    const vec3 ad = norm(el - a0), axis = sr * o;
    const float raised = smooth(.45f, -.35f, dot(ad, -nu));
    const auto armhole = [&] {
      if (raised <= 0) return;
      const vec3 a = turned(side, ad, axis), b = cross(a, axis);
      const float tall = .078f * lerp(1.f, bk, .6f) * (L.fem ? .9f : 1) + ex * .6f, deep = tall * .80f;
      const auto oval = [&](vec3 x) { return (nu + axis * .30f) * (dot(x, nu) * tall) + sf * (dot(x, sf) * deep); };  // further in at the armpit
      const vec3 c = ch + nu * .012f + axis * (torso(.37f, L.fem).x * bk * lo * .90f);
      for (fit.seats = 0; fit.seats < 6 && l[fit.seats].t < .42f; fit.seats++) {
        const float t = l[fit.seats].t;
        hole[fit.seats] = {c + axis * (t * .14f), oval(a), oval(b), 1, 1, T};
        joins[fit.seats] = raised * smooth(.46f, 0, t);
      }
      fit.seat = hole, fit.joins = joins;
    };
    sk.fab = fab.slv;
    n = 0;
    if (tt == 5) {
      l[n++] = {0, .030f * am, 1, 1, T, M_CLOTH, 0};
      const int K = Q == 2 ? 9 : Q ? 8 : 6;
      for (int i = 0; i <= K; i++) {
        const float t = lerp(.10f, 1.86f, (float)i / K), r = lerp(.0575f, .0405f, sat((t - .16f) / 1.7f)) * am;
        l[n++] = {t, i == K ? .036f * am : i ? r * 1.06f : r, 1, 1, T * .80f, M_CLOTH, .3f};
        if (i < K && !Q) l[n++] = {t + 1.76f / K * .5f, r * wide, 1, 1, T * 1.06f, M_CLOTH};
        else if (i < K)
          for (float e : {.28f, .72f}) l[n++] = {t + 1.76f / K * e, r * wide * (((who + i * 5 + q * 3 + (e > .5f)) & 3) * .012f + .985f), 1, 1, T * (e < .5f ? 1.04f : .97f), M_CLOTH};
      }
      l[n++] = {1.90f, .034f * am, 1, 1, dk * .8f, M_CLOTH, 0};
      l[n++] = {1.985f, .0325f * am, 1, 1, dk * .7f, M_CLOTH, 0};
    } else {
      for (const Cut &x : SLEEVES) {
        if (x.detail > detail || (tee && Q && x.t < .4f)) continue;
        const float r = cuff ? x.wide * wide : x.slim;
        l[n++] = {x.t, r * am, x.f, x.k, slv * (tee && x.t < .8f ? .80f : 1), sm, x.slack};
      }
      const auto add = [&](float t, float r, float shd) { l[n++] = {t, r * am, 1, 1, slv * shd, sm, 0}; };
      if (!cuff) {
        if (Q) add(1.88f, .0268f, 1);
        add(1.985f, .0265f, 1);
      } else if (knit) {
        if (Q) add(1.845f, .0400f * wide, .98f), add(1.880f, .0330f, .78f), add(1.900f, .0322f, .92f);
        add(1.985f, .0305f, .86f);
      } else {
        if (Q) add(1.87f, .0395f * wide, 1);
        add(tt == 4 ? 1.925f : 1.955f, .0390f * wide, .82f);
      }
    }
    if (!tee) armhole();
    limb(sk, a0, el, ha, side, {}, l, n, Q == 2 ? 16 : Q ? 12 : 7, 1, cuff ? 2 : 1, .22f, fit);
    if ((L.hero ? tt == 6 : L.stripes) && Q && tt != 0)
      for (float e : {-.03f, .03f}) sk.ribbon(1, n - 2, out + e, out + e, .006f, .006f, L.trim);
    if (Q && cuff && !knit)  // buttons, or the seam that the cuff is set on with
      for (float t : {1.80f, 1.84f}) sk.stud(t * fit.bone, .75f + o * .06f, .0045f, T * .4f, .004f);
    if (tt == 4 && Q) {
      const vec3 d = fd, x = norm(projPlane(sr, d));
      Sec c[] = {{lerp(el, ha, .90f), x * (.0325f * am), cross(x, d) * (.0325f * am), 1, 1, {.60f, .60f, .58f}}, {lerp(el, ha, .975f), x * (.0320f * am), cross(x, d) * (.0320f * am), 1, 1, {.60f, .60f, .58f}}};
      sk.fab = F_CANVAS;
      sk.tube(c, 2, 10, 0, 2);
    }
    if (tee) {
      sk.fab = fab.top;
      n = 0;
      const float z = L.hero ? (L.longS ? 1.f : 1.6f) : L.baggy > 1.3f ? 1.f : .6f, e = .70f + .10f * z;
      static const float C[][3] = {{0, .034f, 0}, {.045f, .0545f, .3f}, {.12f, .0645f, .8f}, {.24f, .0670f, 1}, {.38f, .0670f, 1}, {.52f, .0675f, 1}, {.66f, .0680f, .9f}, {.93f, .0690f, .7f}, {.955f, .0690f, .7f}, {1, .0685f, .7f}};
      for (auto &x : C) {
        if (!Q && (x[0] == .24f || x[0] == .52f || x[0] == .93f || x[0] == .955f)) continue;
        const float t = x[0] < .6f ? x[0] : x[0] == .66f ? e * .84f : e * x[0];
        l[n++] = {t, (x[1] + .0045f * z * smooth(.1f, .7f, t)) * am, 1, 1, T * (x[0] == .955f ? .72f : x[0] == 1 ? .88f : 1), M_CLOTH, x[2]};
      }
      fit.slack = 1.25f + .3f * (z - .6f);
      fit.sag = .010f + .006f * z;
      if (Q) {
        fit.folds = &foldsOf(FO_SLEEVE, who / 2 + q * 2);
        fit.crook = nullptr;
        fit.mirror = !q;
      }
      fit.hem = {-.012f * o, .004f * lean.y};
      armhole();
      limb(sk, a0, el, ha, side, {}, l, n, Q == 2 ? 18 : Q ? 14 : 8, 1, 2, .25f, fit);
    }
    vec3 pm = j[q ? J_PMR : J_PML] - ha;
    float pl = len(pm), grip = sat((pl - .075f) / .04f);
    if (pl < .05f || pl > .135f) {
      pm = restPalm(fd, sf, nu, q);
      grip = 0;
    } else
      pm = pm / pl;
    if (L.bag > 1 && L.bag < 4 && q) grip = 1;
    if (L.hold && !q) grip = 1;
    vec3 hx = projPlane(fd, pm);
    if (len(hx) < .15f) hx = projPlane(-nu, pm);
    hx = norm(hx);
    stamp(m, handMesh(grip > .5f, Q), frame(hx, -pm, q ? cross(-pm, hx) : cross(hx, -pm), ha, L.fem ? .82f : .90f), pal);
    if (L.hold == 1 && !q) {
      m.X = frame(hx, -pm, cross(hx, -pm), ha);
      m.st = S(0x2a2c34, M_PLAIN, .4f);
      m.roundBox({.075f, -.034f, .01f}, {.055f, .011f, .022f}, .006f);
      m.st = S(0x9fb8a0, M_PLAIN, .3f, .1f);
      m.box({.095f, -.046f, .01f}, {.018f, .002f, .015f});
      m.X = mat4();
    }
    if (L.hold == 2 && !q) {
      vec3 c = ha + hx * .06f + pm * .045f;
      m.st = S(0x2f5fa8, M_PLAIN, .6f);
      m.cyl(c - vec3{0, .05f, 0}, c + vec3{0, .055f, 0}, .028f, .037f, 12);
      m.st = S(0xf2efe6, M_PLAIN, .5f);
      m.cyl(c + vec3{0, .055f, 0}, c + vec3{0, .064f, 0}, .040f, .038f, 12);
    }
    if (q && (L.bag == 2 || L.bag == 3)) {
      vec3 h = ha + hx * .085f + pm * .02f, f = norm(flat(hf)), e = L.fem ? vec3{0, .05f, 0} : vec3{};
      m.X = mTrans(h) * mQuat(qbasis(f, {0, 1, 0}));
      if (L.bag == 2) {
        m.st = S(L.bagC, M_PLAIN, .7f);
        Ring b[] = {{{0, -.40f, 0}, {.125f, 0, 0}, {0, 0, .055f}, L.bagC * .85f, M_PLAIN},
                    {{0, -.30f, 0}, {.135f, 0, 0}, {0, 0, .062f}, L.bagC, M_PLAIN},
                    {{0, -.10f, 0}, {.150f, 0, 0}, {0, 0, .050f}, L.bagC, M_PLAIN}};
        for (auto &r : b) r.c += e;
        m.loft(b, 3, 16, true, .35f);
        m.st = S(0xe8e2d2, M_PLAIN);
        for (float o : {-1.f, 1.f}) {
          m.cyl({-.055f, -.10f, o * .03f}, {-.015f, 0, 0}, .003f, .003f, 4, false);
          m.cyl({.055f, -.10f, o * .03f}, {.015f, 0, 0}, .003f, .003f, 4, false);
          m.box(vec3{0, -.24f, o * .062f} + e, {.055f, .035f, .002f});
        }
      } else {
        m.st = cloth(L.bagC, fab.bag, .1f);
        m.roundBox({0, -.185f, 0}, {.205f, .140f, .042f}, .014f);
        m.st = S(0xc9a24a, M_METAL, .3f, 0, .9f);
        for (float o : {-.11f, .11f}) m.box({o, -.085f, .0f}, {.012f, .012f, .044f});
        m.st = S(0x1a1a1c, M_PLAIN, .5f);
        m.box({0, -.012f, 0}, {.055f, .010f, .012f});
        for (float o : {-.048f, .048f}) m.box({o, -.03f, 0}, {.007f, .022f, .010f});
      }
      m.X = mat4();
    }
  }

  // ---- neck and head
  vec3 fw = norm(j[J_LOOK] - hd), hu = norm(projPlane(norm(hd - j[J_NECK]), fw)), rt = cross(fw, hu), nx = norm(projPlane(sr, hu)), nz = cross(hu, nx);
  const float nr = (L.fem ? .0380f : .0480f) * lerp(1.f, bk, .5f) + .004f * L.belly;
  {
    const vec3 q = j[J_NECK], back = fw * -.017f;
    Sec c[] = {{ch + nu * .108f, sr * (nr * 1.42f), sf * (nr * 1.20f), 1, 1.10f, L.skin * .84f, M_SKIN},
               {ch + nu * .140f - sf * .003f, sr * (nr * 1.14f), sf * (nr * 1.06f), 1, 1.12f, L.skin * .92f, M_SKIN},
               {lerp(q, hd, .28f) - fw * .010f, nx * nr, nz * nr, 1, 1.10f, L.skin * .96f, M_SKIN},
               {lerp(q, hd, .60f) + back * .9f, nx * nr, nz * nr, 1, 1.05f, L.skin * .94f, M_SKIN},
               {hd - hu * .030f + back, nx * nr, nz * nr, .9f, 1.05f, L.skin * .92f, M_SKIN},
               {hd - hu * .004f + back, nx * (nr * .9f), nz * (nr * .9f), .8f, 1.1f, L.skin * .9f, M_SKIN}};
    sk.tube(c, 6, Q ? sg : 7, 0, 0);
  }
  mat4 X = frame(fw, hu, rt, hd, headScale(L));
  const float grey = sat((std::min(L.hair.x, std::min(L.hair.y, L.hair.z)) - .28f) * 3);
  pal[C_SKIN] = flesh(L.skin, 0, F_STUBBLE);
  pal[C_LIP] = flesh(L.fem ? lerp(L.skin * vec3{.90f, .74f, .72f}, vec3{.60f, .20f, .20f}, .30f) : L.skin * vec3{.88f, .74f, .72f}, .5f, F_STUBBLE);
  pal[C_WHITE] = flesh(lerp(vec3{.78f, .74f, .69f}, L.skin, .16f), 0, F_WET);
  pal[C_IRIS] = flesh(L.eye * 1.25f, 0, F_WET);
  pal[C_LACE] = S(0xffffff, M_PLAIN, .4f);
  pal[C_HAIR] = cloth(L.hair, L.hairT == 2 ? F_JERSEY : F_HAIR, 0);
  pal[C_HAT] = cloth(L.hat, fab.hat, L.hatT == 5 ? .15f : .03f);
  pal[C_HAT2] = L.hatT == 6 ? S({.022f, .022f, .026f}, M_PLAIN, .28f) : cloth(L.hat * (L.hatT == 4 ? .4f : .75f), fab.hat, 0);
  pal[C_TRIM] = L.hatT == 6 ? S(0xc9a24a, M_METAL, .3f, 0, .9f) : cloth(L.hat, fab.hat);
  if (L.hatT == 7) pal[C_HAT] = S(L.hat, M_PLAIN, .35f);
  pal[C_TIP] = cloth(lerp(L.hair, vec3{.74f, .62f, .40f}, .42f), F_HAIR, 0);
  const vec3 whisker = L.hair * lerp(vec3{1, 1, 1}, vec3{1.03f, .97f, .90f}, grey);  // grey looks blue on skin unless it is a warm grey
  const Growth grow{L.beard == 2 ? 1.f : L.beard == 3 ? .72f : 0.f, L.beard == 1 ? 1.f : 0.f, L.hairT == 3 ? .85f : L.hairT == 7 || L.hairT == 2 ? .85f : L.hairT == 8 ? .16f : 0.f,
                    whisker, lerp(lerp(whisker, vec3{.30f, .20f, .13f}, .35f * (1 - grey)) * lerp(.62f, .40f, grey), L.skin * .45f, .12f + .20f * grey), L.beard == 3 ? .34f + .25f * grey : .92f, L.beard == 3 ? 0 : .0045f};
  if (!Q && expr.blink > .5f) pal[C_WHITE] = pal[C_IRIS] = flesh(L.skin, 0, F_STUBBLE);
  const Expr &e = expr;
  const bool moves = Q && (e.blink != 0 || e.lids != 0 || e.yaw != 0 || e.pitch != 0 || e.jaw != 0 || e.lips != 0 || e.brow != 0 || e.knit != 0 || e.smile != 0);
  const Mien mien(e, SHAPE[faceIndex(L)].eyeZ);
  stampHead(m, headMesh(Q, faceIndex(L), L.fem, L.age), X, pal, grow, moves ? &mien : nullptr);
  if (L.hairT != 3) {
    Growth g = grow;
    g.crop = 1;
    stampHead(m, hairMesh(L.hairT, L.cut, L.hatT > 0, Q), X, pal, g);
  }
  if (L.hatT == 2 && L.capBack)
    stamp(m, hatMesh(2, Q), X * frame({-1, 0, 0}, {0, 1, 0}, {0, 0, -1}, {.004f, .008f, 0}), pal);
  else if (L.hatT)
    stamp(m, hatMesh(L.hatT, Q), X, pal);
  if (Q || L.glasses || L.phones) {
    m.X = X;
    if (L.hero && L.hatT) {
      if (L.outfit.style[3] == 5) {
        m.st = cloth(L.hat*.76f,fab.hat);
        m.X = frame(norm(fw + hu * .20f), norm(hu - fw * .20f), rt * .845f, hd, headScale(L));  // the turned-up edge: oval like the head, and higher in front
        m.cyl({-.010f,.032f,0},{-.010f,.084f,0},.114f,.117f,32);
        m.X = X;
        m.st = cloth(L.hat,fab.hat);
        m.ball({-.012f,.171f,0},{.033f,.031f,.033f},12,8);
      }
      float sign = L.capBack ? -1.f : 1.f;
      patch(3,{L.capBack ? -.126f : .108f,.084f,0},{0,0,-.034f*sign},{-.005f*sign,.022f,0});
    }
    if (L.glasses) {
      static const unsigned metal[] = {0x9aa0a6, 0xb89a58, 0x4a4c50}, plastic[] = {0x17171a, 0x3a2416, 0x241c1a}, large[] = {0x6a4428, 0x8a6a54, 0x3a3036};
      const int k = (unsigned)(L.face + L.cut) % 3;
      Finish e[C_N];
      if (L.specs == SP_PLASTIC || L.specs == SP_SUN) e[C_TRIM] = S(plastic[k], M_PLAIN, .28f);
      else if (L.specs == SP_LARGE) e[C_TRIM] = S(large[k], M_PLAIN, .28f);
      else e[C_TRIM] = S(metal[k], M_METAL, .32f, 0, .8f);
      e[C_LACE] = e[C_TRIM];
      e[C_SOLE] = S({.045f, .040f, .038f}, M_PLAIN, .10f);
      stamp(m, specsMesh(std::min(std::max(L.specs, 0), SP_N - 1), Q), X, e);
    }
    if (L.phones) {
      m.st = S(0xb8bcc2, M_METAL, .35f, 0, .8f);
      vec3 a{-.01f, .0f, .088f};
      const int K = Q ? 10 : 6;
      for (int i = 0; i < K; i++) {
        float t = PI * (i + 1) / K;
        const float r = L.hatT == 1 || L.hairT == 2 ? 1.12f : L.hatT || L.hairT == 3 || L.hairT == 7 || L.hairT == 8 ? 1 : 1.05f, w = cosf(t);
        vec3 b{-.01f, .150f * powf(fabsf(sinf(t)), .85f) * r, .092f * r * sgn(w) * powf(fabsf(w), .72f)};
        m.cyl(a, b, .005f, .005f, Q ? 5 : 3, false);
        a = b;
      }
      for (float o : {-1.f, 1.f}) {
        m.st = S(0x17171a, M_PLAIN, .6f);
        m.cyl({-.008f, .002f, o * .076f}, {-.008f, .002f, o * .098f}, .034f, .030f, Q ? 12 : 7);
        m.st = S(L.trim, M_PLAIN, .4f);
        if (Q) m.cyl({-.008f, .002f, o * .098f}, {-.008f, .002f, o * .101f}, .018f, .016f, 10);
      }
    }
    m.X = mat4();
  }

  // ---- extras
  if (L.wear) {
    const int w = L.wear;
    auto band = [&](float v0, float v1, float lo_, float ex_, vec3 col) {
      Sec c[] = {ring(v0, lo_, ex_ - .003f, col * .8f), ring(v0 + .004f, lo_, ex_, col), ring(v1 - .004f, lo_, ex_, col),
                 ring(v1, lo_, ex_ - .003f, col * .8f)};
      sk.tube(c, 4, ts, 0, 0);
    };
    auto front = [&](float v) {
      vec3 t = torso(v, L.fem);
      return t.y * lo * bk + ex + L.belly * .092f * lo * bk * expf(-(v - .13f) * (v - .13f) * 60);
    };
    auto on = [&](float x, float v, float z) { const Sec e = ring(v, 1, 0, {}); return e.c + sr * x + e.b * (z * front(v)); };
    if ((w & WR_VEST) && !Q) band(.055f, .090f, lo * 1.02f, ex + .006f, {.62f, .64f, .62f});
    if ((w & (WR_BELT | WR_POUCH)) && !Q) {
      const vec3 t = torso(.02f, L.fem) * bk;
      m.X = frame(hf, up, hr, pv);
      m.st = w & WR_BELT ? S(0x17171a, M_PLAIN, .45f) : cloth(L.bagC, F_CANVAS);
      if (w & WR_BELT) m.box({.010f, -.045f, t.x * 1.1f + .036f}, {.038f, .088f, .018f}), m.box({-.035f, .018f, -t.x * 1.1f - .030f}, {.022f, .056f, .015f});
      else m.box({t.y * 1.1f + .048f + L.belly * .05f, .005f, .02f}, {.034f, .048f, .088f});
      m.X = mat4();
    }
    if ((w & (WR_BELT | WR_POUCH)) && Q) {
      sk.fab = F_LEATHER;
      mat4 B = frame(hf, up, hr, pv);
      vec3 t = torso(.02f, L.fem) * bk;
      m.X = B;
      if (w & WR_BELT) {
        m.st = S(0xb8bcc2, M_METAL, .3f, 0, .9f);
        m.box({t.y * 1.1f + .022f, .016f, 0}, {.004f, .017f, .024f});
        m.st = S(0x17171a, M_PLAIN, .45f);
        m.roundBox({.010f, -.055f, t.x * 1.1f + .036f}, {.038f, .078f, .017f}, .008f);
        m.st = S(0x0f0f11, M_PLAIN, .5f);
        m.roundBox({-.018f, .034f, t.x * 1.1f + .038f}, {.018f, .034f, .013f}, .004f);
        m.st = S(0x1c1c20, M_PLAIN, .5f);
        m.roundBox({-.035f, .018f, -t.x * 1.1f - .030f}, {.022f, .056f, .015f}, .004f);
        if (!(w & WR_VEST)) {
          m.cyl({-.045f, .07f, -t.x * 1.1f - .030f}, {-.045f, .14f, -t.x * 1.1f - .030f}, .005f, .004f, 6);
          for (float o : {-1.f, 1.f}) m.roundBox({t.y * .9f + .016f, .008f, o * t.x * .62f}, {.012f, .026f, .024f}, .005f);
        }
        m.roundBox({-t.z * 1.1f - .020f, .010f, .05f}, {.014f, .028f, .030f}, .005f);
      } else {
        m.st = cloth(L.bagC, F_CANVAS);
        m.roundBox({t.y * 1.1f + .052f + L.belly * .05f, .005f, .02f}, {.036f, .052f, .092f}, .022f);
        m.st = S(0xb8bcc2, M_METAL, .35f, 0, .8f);
        m.box({t.y * 1.1f + .088f + L.belly * .05f, .030f, .02f}, {.002f, .002f, .070f});
      }
      m.X = mat4();
    }
    if ((w & WR_BADGE) && Q) {
      vec3 c = on(-.072f, .365f, .97f);
      m.X = frame(sf, nu, sr, c);
      m.st = S(0xd2aa48, M_METAL, .25f, 0, .95f);
      m.ball({0, 0, 0}, {.007f, .024f, .019f}, 8, 6);
      m.box({-.002f, -.002f, .144f}, {.004f, .006f, .026f});
      m.X = mat4();
    }
    if ((w & WR_PATCH) && Q)
      for (int q = 0; q < 2; q++) {
        vec3 a = j[q ? J_SHR : J_SHL], b = j[q ? J_ELR : J_ELL], d = norm(b - a), o = norm(projPlane(sr * (q ? 1.f : -1.f) + sf * .15f, d));
        m.X = frame(o, -d, cross(o, -d), lerp(a - nu * .02f - sr * (q ? .040f : -.040f), b, .34f) + o * (.0600f * am * wide));
        m.st = cloth(rgb(0x24427e), F_CANVAS, 0);
        m.ball({0, 0, 0}, {.006f, .036f, .029f}, 8, 6);
        m.st = cloth(rgb(0xd2aa48), F_CANVAS, 0);
        m.ball({.003f, .004f, 0}, {.005f, .018f, .014f}, 7, 5);
        m.X = mat4();
      }
    if ((w & WR_BRASS) && Q) {
      m.st = S(0xd2aa48, M_METAL, .25f, 0, .95f);
      for (float v : {.02f, .11f, .20f, .29f})
        for (float o : {-1.f, 1.f}) m.ball(on(o * (.040f + .06f * v), v, 1.02f), {.0085f, .0085f, .0085f}, 7, 5);
      for (float o : {-1.f, 1.f}) {
        m.X = frame(sf, nu * .86f + sr * (o * .51f), sr * .86f - nu * (o * .51f), nape(.466f, o > 0 ? 0 : PI, .013f));
        m.roundBox({0, 0, 0}, {.030f, .005f, .044f}, .004f);
        m.X = mat4();
      }
    }
    if ((w & WR_SCARF) && Q) {  // wound round the neck twice, never quite level, pleated along its length
      sk.fab = F_KNIT;
      const int K = Q == 2 ? 24 : 16, M = Q == 2 ? 10 : 8, W = K + 1;
      for (int e = 0; e < 2; e++) {
        static thread_local vec3 p[11 * 25];
        static thread_local float sd[11 * 25];
        for (int i = 0; i <= K; i++) {
          const float a = TAU * (i % K) / K, v = (e ? .508f : .484f) + (e ? .009f : -.006f) * sinf(a + 2.2f * lean.x) - .010f * sinf(a) * !e, r = (e ? .018f : .033f) + .004f * wander(a + e * 3), fat = 1 + .12f * sinf(a * 2 + who % 5 + e);
          for (int k = 0; k <= M; k++) {
            const float b = TAU * (k % M) / M, pl = 1 + .13f * sinf(b * 3 + sinf(a) * 1.5f + e), c = cosf(b), s_ = sinf(b);
            p[k * W + i] = nape(std::max(v, .49f), a, r + c * .019f * fat * pl) + nu * (v - std::max(v, .49f) + s_ * .027f * fat * pl);
            sd[k * W + i] = (s_ < -.3f ? .72f : 1) * (c < -.3f ? .7f : 1) * (.84f + .16f * pl);
          }
        }
        // each ring of the wrap faces away from its own core, so its two halves are laid apart
        const uint32_t v0 = (uint32_t)m.out->v.size();
        sk.grid(p, sd, M, K, ch + nu * .12f, {.62f, .20f}, L.top2, .3f);
        for (int k = 0; k <= M; k++)
          for (int i = 0; i <= K; i++) {
            Vtx &x = m.out->v[v0 + k * W + i];
            vec3 core{0, 0, 0};
            for (int z = 0; z < M; z++) core += p[z * W + i] * (1.f / M);
            const int l_ = ((k + M - 1) % M) * W, h_ = (k + 1) % M * W;
            vec3 nn = norm(cross(p[k * W + (i + 1) % K] - p[k * W + (i + K - 1) % K], p[h_ + i] - p[l_ + i]));
            x.n = dot(nn, p[k * W + i] - core) < 0 ? -nn : nn;
          }
      }
    }
    if ((w & WR_CAMERA) && !Q) {
      m.X = frame(sf, nu, sr, lens + sf * .034f);
      m.st = S(0x1a1a1e, M_PLAIN, .45f);
      m.box({0, .002f, 0}, {.024f, .040f, .064f});
      m.st = S(0x101014, M_PLAIN, .3f);
      m.cyl({.02f, -.004f, .008f}, {.062f, -.004f, .008f}, .028f, .026f, 7);
      m.X = mat4();
    }
    if ((w & WR_CAMERA) && Q) {
      sk.fab = F_CANVAS;
      m.X = frame(sf, nu, sr, lens + sf * .034f);
      m.st = S(0x1a1a1e, M_PLAIN, .45f);
      m.roundBox({0, 0, 0}, {.024f, .036f, .064f}, .007f);
      m.st = S(0xa8acb2, M_METAL, .35f, 0, .8f);
      m.box({0, .038f, 0}, {.020f, .006f, .050f});
      m.st = S(0x101014, M_PLAIN, .3f);
      m.cyl({.02f, -.004f, .008f}, {.062f, -.004f, .008f}, .028f, .026f, 14);
      m.st = S(0x3a4a68, M_PLAIN, .1f);
      m.cyl({.0615f, -.004f, .008f}, {.0665f, -.004f, .008f}, .020f, .020f, 12);
      m.X = mat4();
    }
  }

  // ---- bags worn on the body
  float dp = bk * (tt == 5 ? 1.25f : tt == 0 ? 1.08f : 1.18f);
  if (L.bag == 1) {
    m.X = frame(sf, nu, sr, ch);
    float b = -.110f * dp;
    Ring r[] = {{{b - .06f, -.275f, 0}, {.050f, 0, 0}, {0, 0, .115f}, L.bagC * .8f}, {{b - .068f, -.24f, 0}, {.078f, 0, 0}, {0, 0, .140f}, L.bagC},
                {{b - .070f, -.08f, 0}, {.082f, 0, 0}, {0, 0, .146f}, L.bagC},       {{b - .060f, .06f, 0}, {.072f, 0, 0}, {0, 0, .138f}, L.bagC},
                {{b - .045f, .115f, 0}, {.045f, 0, 0}, {0, 0, .110f}, L.bagC},       {{b - .035f, .13f, 0}, {.012f, 0, 0}, {0, 0, .06f}, L.bagC * .9f}};
    for (Ring &x : r) x.rough = .2f;
    m.st = cloth(L.bagC, fab.bag);
    const size_t v0 = m.out->v.size();
    m.loft(r, 6, Q ? 18 : 10, true, .62f);
    if (Q) {
      Ring k[] = {{{b - .120f, -.235f, 0}, {.030f, 0, 0}, {0, 0, .100f}, L.bagC * .85f},
                  {{b - .128f, -.20f, 0}, {.044f, 0, 0}, {0, 0, .112f}, L.bagC * .92f},
                  {{b - .128f, -.10f, 0}, {.042f, 0, 0}, {0, 0, .112f}, L.bagC * .92f},
                  {{b - .120f, -.065f, 0}, {.020f, 0, 0}, {0, 0, .100f}, L.bagC * .7f}};
      for (Ring &x : k) x.rough = .2f;
      m.loft(k, 4, 14, true, .6f);
      m.st = S(0xc8ccd0, M_METAL, .3f, 0, .8f);
      m.box({b - .170f, -.10f, .05f}, {.004f, .016f, .004f});
    }
    metres(*m.out, v0, .75f, .42f);
    m.X = mat4();
  }
  if (L.bag == 4) {
    vec3 b = pv - hr * (.215f * bk) - up * .02f - hf * .02f;
    m.X = frame(hf, up, hr, b);
    m.st = cloth(L.bagC, fab.bag);
    m.roundBox({0, 0, 0}, {.130f, .095f, .042f}, .022f);
    m.st = cloth(L.bagC * .75f, fab.bag);
    m.roundBox({0, .035f, -.036f}, {.120f, .050f, .012f}, .008f);
    m.X = mat4();
  }
  m.st.param = 0;  // lofts keep it: a dog drawn next must not come out in denim
}

// ---- the board: deck with kicks and concave, grip, graphic, trucks, wheels ----
void buildBoard(MB &m, vec4 graphic, int deck) {
  unsigned wheel = Outfits::wheels[deck];
  const int N = 26, K = 8;
  auto prof = [](float x) {
    float a = fabsf(x);
    return a > .245f ? powf((a - .245f) / .16f, 1.5f) * .062f : 0.f;
  };
  auto wid = [](float x) {
    float a = fabsf(x), e = .30f;
    return a > e ? .103f * sqrtf(std::max(0.f, 1 - powf((a - e) / (BOARD_HALF - e), 2.3f))) : .103f;
  };
  for (int side = 0; side < 2; side++)
    for (int i = 0; i < N; i++)
      for (int k = 0; k < K; k++) {
        float x0 = lerp(-BOARD_HALF, BOARD_HALF, (float)i / N), x1 = lerp(-BOARD_HALF, BOARD_HALF, (float)(i + 1) / N);
        float v0 = -1 + 2.f * k / K, v1 = v0 + 2.f / K;
        auto P = [&](float x, float v) { return vec3{x, DECK_Y + prof(x) + .007f * v * v - (side ? .012f : 0), v * wid(x)}; };
        vec3 a = P(x0, v0), b = P(x1, v0), c = P(x1, v1), d = P(x0, v1);
        if (side) {
          m.st = S({1, 1, 1}, M_SIGN, .3f, 0, 1);
          auto U = [&](vec3 p) { return vec2{lerp(graphic.x, graphic.z, p.x / (2 * BOARD_HALF) + .5f), lerp(graphic.y, graphic.w, p.z / .206f + .5f)}; };
          vec3 n{0, -1, 0};
          uint32_t q = m.vert(a, n, U(a));
          m.vert(b, n, U(b));
          m.vert(c, n, U(c));
          m.vert(d, n, U(d));
          m.tri(q, q + 1, q + 2);
          m.tri(q, q + 2, q + 3);
        } else {
          m.st = S(deck && (i == 4 || (i == 6 && deck%2)) ? wheel : 0x1a1a1c, M_GRIP, .95f);
          m.quad(d, c, b, a);
        }
      }
  m.st = S(0xd8a860, M_PLAIN, .6f);
  for (int s = -1; s <= 1; s += 2)
    for (int i = 0; i < N; i++) {
      float x0 = lerp(-BOARD_HALF, BOARD_HALF, (float)i / N), x1 = lerp(-BOARD_HALF, BOARD_HALF, (float)(i + 1) / N);
      vec3 a{x0, DECK_Y + prof(x0) + .007f, s * wid(x0)}, b{x1, DECK_Y + prof(x1) + .007f, s * wid(x1)}, dn{0, -.012f, 0};
      m.quad(a + dn, b + dn, b, a);
    }
  for (float s : {-.215f, .215f}) {
    m.st = S(0xb8bcc2, M_METAL, .3f, 0, .95f);
    m.box({s, DECK_Y - .018f, 0}, {.042f, .006f, .028f});
    m.box({s - sgn(s) * .008f, DECK_Y - .038f, 0}, {.018f, .02f, .016f});
    m.cyl({s, .030f, -.07f}, {s, .030f, .07f}, .012f, .012f, 8);
    m.st = S(wheel, M_PLAIN, .35f);
    for (float w : {-.086f, .086f}) {
      m.cyl({s, .0275f, w - .017f}, {s, .0275f, w + .017f}, .0275f, .0275f, 16);
      m.st = S(0xb8bcc2, M_METAL, .3f, 0, .9f);
      m.cyl({s, .0275f, w - .019f}, {s, .0275f, w + .019f}, .011f, .011f, 8);
      m.st = S(wheel, M_PLAIN, .35f);
    }
    m.st = S(0xc8ccd0, M_METAL, .3f, 0, .9f);
    for (float a : {-.03f, .03f})
      for (float b : {-.018f, .018f}) m.box({s + a, DECK_Y + .002f, b}, {.004f, .0015f, .004f});
  }
}

// ---- skater pose: a vector of parameters, every one eased toward a target ----
// Feet are given on the deck: along the board, height over the grip, across toward the toes, then yaw toward the nose, pitch (toe up) and roll.
Pose restPose() {
  Pose p;
  p[P_CROUCH] = .15f;
  p[P_BEND] = .20f;
  p[P_TWIST] = .55f;
  p[P_HIPTW] = .12f;
  p[P_LX] = .20f;
  p[P_RX] = -.25f;
  p[P_LYAW] = .50f;
  p[P_RYAW] = .06f;
  p[P_ALX] = .14f;
  p[P_ALY] = -.46f;
  p[P_ALZ] = .12f;
  p[P_ARX] = -.12f;
  p[P_ARY] = -.47f;
  p[P_ARZ] = .10f;
  return p;
}
float deckRise(float x) {
  float a = fabsf(x);
  return a > .245f ? powf((std::min(a, BOARD_HALF) - .245f) / .16f, 1.5f) * .062f : 0.f;
}
// Board frame: F toward the front (left) foot, U out of the deck, T = toe side. `body` is the up axis the rider balances around.
Skel skaterSkel(const Pose &p, vec3 board, quat bq, vec3 body, vec3 look, vec3 grabPt) {
  vec3 F = qrot(bq, {1, 0, 0}), U = qrot(bq, {0, 1, 0}), T = qrot(bq, {0, 0, 1});
  BodyIn b;
  vec3 top = board + U * DECK_Y;
  vec3 Bt = norm(projPlane(T, body)), Bf = norm(cross(body, Bt));
  if (dot(Bf, F) < 0) Bf = -Bf;
  auto foot = [&](const float *q, vec3 &an, vec3 &toe, vec3 &up) {  // pitching pivots on the ball or the heel; a standing foot follows the kick of the deck
    float on = smooth(.09f, .01f, fabsf(q[1])), r0 = deckRise(q[0] - .035f), r1 = deckRise(q[0] + .035f), rl = q[5] - on * atanf((r1 - r0) / .07f),
          sp = sinf(q[4]), cp = cosf(q[4]);
    vec3 d0 = norm(T * cosf(q[3]) + F * sinf(q[3])), n = norm(U * cosf(rl) + F * sinf(rl));
    d0 = norm(projPlane(d0, n));
    vec3 c = top + F * q[0] + U * (q[1] + on * (.006f + std::max(r0, r1) * .8f)) + T * q[2], d = d0 * cp + n * sp;
    up = n * cp - d0 * sp;
    float pv = q[4] < 0 ? .065f : -.105f;
    vec3 at = c + d0 * pv;
    an = at - d * (pv + .055f) + up * ANKLE;
    toe = an + d * .15f;
  };
  foot(&p.v[P_LX], b.anL, b.toeL, b.upL);
  foot(&p.v[P_RX], b.anR, b.toeR, b.upR);
  float cr = p[P_CROUCH], h = lerp(.845f, .36f, cr);
  vec3 mid = top + U * ANKLE;
  float ht = p[P_HIPTW], tw = p[P_TWIST], bd = p[P_BEND];
  b.up = norm(body - Bf * p[P_TILT] * .6f);
  b.hipR = norm(-Bf * cosf(ht) + Bt * sinf(ht));
  b.pelvis = mid + body * h - (Bt * cosf(ht) + Bf * sinf(ht)) * (.04f + .19f * cr) + Bf * p[P_SHX] + Bt * p[P_SHZ];
  for (int it = 0; it < 4; it++)
    for (int q = 0; q < 2; q++) {
      vec3 hp = b.pelvis + b.hipR * (q ? .095f : -.095f) - b.up * .03f, d = (q ? b.anR : b.anL) - hp;
      float l = len(d);
      if (l > .842f) b.pelvis += d * (1 - .842f / l);
    }  // never leave a foot out of reach
  vec3 fd = norm(Bt * cosf(tw * .8f) + Bf * sinf(tw * .8f));
  b.spine = norm(body * cosf(bd) + fd * sinf(bd) - Bf * p[P_TILT]);
  b.shR = norm(projPlane(-Bf * cosf(tw) + Bt * sinf(tw), b.spine));
  float g = sat(fabsf(p[P_GRAB])), go = sgn(dot(grabPt - board, T));
  bool rt = p[P_GRAB] > 0;
  vec3 gw = grabPt + T * (go * .024f) + U * .060f;  // wrist just outside the edge, fingers under the deck
  for (int it = 0; it < 6 && g > .01f; it++) {
    vec3 sh = b.pelvis + b.spine * .36f + norm(b.spine + b.up * .5f) * .085f + b.shR * (rt ? .185f : -.185f), d = gw - sh;
    float e = std::max(0.f, len(d) - .535f) * g;
    d = norm(d);
    b.pelvis += d * (e * .55f);
    b.spine = norm(b.spine + projPlane(d, b.spine) * (e * 1.5f));
    b.shR = norm(projPlane(b.shR + d * (rt ? e : -e), b.spine));
  }  // the body folds until the arm is long enough
  {
    vec3 f = norm(cross(body, b.shR)), v = norm(projPlane(look, body));
    float a = atan2f(dot(cross(v, f), body), dot(f, v)), m = clampf(a, -1.25f, 1.25f);
    b.look = norm((f * cosf(m) + cross(f, body) * sinf(m)) * len(projPlane(look, body)) + body * dot(look, body));
  }  // the neck only turns so far
  vec3 ch = b.pelvis + b.spine * .36f + norm(b.spine + b.up * .5f) * .085f, sl = ch - b.shR * .185f, sr = ch + b.shR * .185f;
  b.haL = sl + Bf * p[P_ALX] + body * p[P_ALY] + Bt * p[P_ALZ];
  b.haR = sr + Bf * p[P_ARX] + body * p[P_ARY] + Bt * p[P_ARZ];
  if (g > .01f) {
    vec3 &ha = rt ? b.haR : b.haL;
    ha = lerp(ha, gw, g);
    if (g > .5f) (rt ? b.pmR : b.pmL) = T * (-go * .118f);
  }
  vec3 tl = norm(b.toeL - b.anL), trr = norm(b.toeR - b.anR);
  b.kneeL = projPlane(tl, U) - Bf * .12f + body * .1f;
  b.kneeR = projPlane(trr, U) + Bf * .02f + body * .1f;
  b.elbL = -Bt * .7f - body * .7f + Bf * .35f;
  b.elbR = -Bt * .7f - body * .7f - Bf * .35f;
  return solveBody(b);
}

// ---- walking, jogging, sprinting ----
float strideOf(float v) {
  static const float T[][2] = {{0, 1.32f}, {1.6f, 1.32f}, {2.4f, 1.72f}, {3.9f, 2.45f}, {5.5f, 3.2f}, {7.2f, 3.9f}, {9, 4.5f}};
  return v < 1.6f ? 1.32f : curve(T, 7, v);
}
vec3 shoulderAt(const BodyIn &b, int q) { return b.pelvis + b.spine * .36f + norm(b.spine + b.up * .5f) * (.085f + b.shrug) + b.shR * (q ? b.shW : -b.shW); }
// ---- how people carry themselves ----
// All of it depends on the time, the person and his look alone, so that a replay shows the same. roll() with salts from 40 on belongs to this part.
struct Gait {
  float lead, wide, toes, swing, skew, apart, lean, chin, bounce, turn, hips, rock, lag, heel, push, bend, breath;
};  // lead: which foot he likes to have in front; wide: share of the usual distance between the feet; toes: turned out, rad; swing, skew: of the arms, and how
    // unlike the two are; apart: how much farther from the body they hang, m; lean, chin: posture; bounce; turn, hips: twist of shoulders and hips against each other; rock: the trunk goes over the standing leg;
    // lag: by how much of a cycle the shoulders follow the hips; heel, push: of the foot setting down and leaving the ground; bend: of the elbows
static float oldness(const Look &L) { return smooth(.50f, 1.f, L.age); }
static float stoutness(const Look &L) { return sat((L.bulk - 1.06f) * 3 + .55f * L.belly + .55f * L.paunch); }
static Gait gaitOf(const Look &L, int id) {
  if (L.hero) return {1, 1, .10f, 1, 0, 0, 0, 0, 1, 1, 1, 0, .035f, 1, 1, 0, 1};
  const auto r = [&](int k, float a, float b) { return lerp(a, b, roll(id, k, 40)); };
  const float old = oldness(L), fat = stoutness(L), w = L.fem ? 1.f : 0.f;
  Gait g;
  g.lead = roll(id, 0, 40) < .5f ? -1.f : 1.f;
  g.wide = r(1, .66f, 1.24f) + .35f * old + .35f * fat;
  g.toes = r(2, .02f, .19f) + .07f * fat + .05f * old - .04f * w;
  g.swing = r(3, .50f, 1.38f) * (1 - .38f * old) * (1 - .10f * fat);
  g.skew = r(4, -.20f, .20f);
  g.apart = r(16, -.022f, .012f) + .012f * fat;
  g.lean = r(5, -.045f, .040f) + .095f * old - .02f * fat;
  g.chin = r(6, -.055f, .045f) - .06f * old;
  g.bounce = r(7, .65f, 1.35f) * (1 - .45f * old);
  g.turn = r(8, .65f, 1.35f) * (1 - .35f * old);
  g.hips = r(9, .75f, 1.20f) * (1 + .20f * w) * (1 - .25f * old);
  g.rock = r(10, -.012f, .010f) + .030f * fat + .012f * old;
  g.lag = r(11, .025f, .055f);
  g.heel = r(12, .70f, 1.f) * (1 - .45f * old);
  g.push = r(13, .82f, 1.f) * (1 - .22f * old);
  g.bend = r(14, 0, 1) * r(15, 0, 1);
  g.breath = 1 + .35f * old + .35f * fat;
  return g;
}
float paceOf(const Look &L) { return 1.05f - .24f * oldness(L) - .08f * stoutness(L) - .04f * L.age; }
// Time in stretches of uneven length, P seconds on average. Returns the seconds since the current one, number k, began; left: until it ends. None is shorter
// than (1 - ragged) * P.
static float stretch(float t, int id, int salt, float P, float ragged, int &k, float *left = nullptr) {
  const float x = t / P + 7 * roll(id, 0, salt);
  const auto edge = [&](int i) { return i + ragged * roll(id, i, salt + 1); };
  k = (int)floorf(x);
  if (x < edge(k)) k--;
  if (left) *left = (edge(k + 1) - x) * P;
  return (x - edge(k)) * P;
}
static float breathAt(float t, int id) {  // -1 .. 1, in faster than out, about fifteen a minute
  const float a = t * (1.35f + .4f * roll(id, 0, 50)) + TAU * roll(id, 1, 50);
  return sinf(a + .35f * sinf(a));
}
// Somebody who stands puts his weight on one leg, and after some seconds on the other. Now and then the free foot finds a new place, but only once the weight is
// off it, and lifted.
struct Stand {
  float weight = 0;         // -1 all on the left leg .. 1 on the right one
  float x[2] = {}, side[2] = {}, turn[2] = {}, lift[2] = {};  // of each foot, against where it stands usually: forward, outward, toes outward, height
};
static Stand standAt(float t, int id) {
  static constexpr float T = 1.7f;
  Stand r;
  int k;
  const float P = 8 + 5 * roll(id, 2, 50), s = stretch(t, id, 51, P, .5f, k);
  const auto leg = [&](int i) { return (i + id) & 1 ? 1 : 0; };  // which one carries him
  const auto much = [&](int i) { return (leg(i) ? 1.f : -1.f) * (roll(id, i, 53) < .18f ? .15f : lerp(.55f, 1.f, roll(id, i, 54))); };
  r.weight = lerp(much(k - 1), much(k), smooth(0, T, s));
  for (int q = 0; q < 2; q++) {
    const auto at = [&](int i, float *o) {
      const bool moves = roll(id, i, 55) < .55f;
      o[0] = moves ? lerp(-.045f, .065f, roll(id, i, 56)) : 0;
      o[1] = moves ? lerp(-.015f, .045f, roll(id, i, 57)) : 0;
      o[2] = moves ? lerp(-.12f, .20f, roll(id, i, 58)) : 0;
    };
    float a[3], b[3];
    const bool free_ = leg(k) != q;
    at(free_ ? k - 2 : k - 1, a), at(free_ ? k : k - 1, b);
    const float u = free_ ? sat((s - .55f * T) / (.40f * T)) : 1, w = u * u * (3 - 2 * u);
    r.x[q] = lerp(a[0], b[0], w), r.side[q] = lerp(a[1], b[1], w), r.turn[q] = lerp(a[2], b[2], w);
    r.lift[q] = std::min(.022f, .3f * (fabsf(a[0] - b[0]) + fabsf(a[1] - b[1])) + .05f * fabsf(a[2] - b[2])) * sinf(PI * u);
  }
  return r;
}
// Where the head turns while nobody looks at anything in particular: rests, then turns, mostly near straight ahead. The shoulders come after it, slower and less.
static void glanceAt(float t, int id, float &head, float &nod, float &chest) {
  int k;
  const float s = stretch(t, id, 60, 3.6f + 2.4f * roll(id, 3, 50), .55f, k);
  const auto to = [&](int i) {
    const float a = roll(id, i, 62) * 2 - 1;
    return roll(id, i, 63) < .35f ? .10f * a : .62f * a;
  };
  const auto down = [&](int i) { const float a = roll(id, i, 64); return a < .2f ? -.16f * (1 - a * 3) : .05f * (a - .5f); };
  const float a = to(k - 1), b = to(k), w = smooth(0, .30f + .55f * fabsf(b - a), s);
  head = lerp(a, b, w);
  nod = lerp(down(k - 1), down(k), w);
  chest = .32f * lerp(a, b, smooth(.12f, 1.5f, s));
}
// What the arms do while he stands: hang, or for a while one of the things people do with them. on: how far they are in it.
enum Rest { RS_HANG, RS_POCKETS, RS_FOLD, RS_HIPS, RS_HIP, RS_CLASP, RS_BEHIND, RS_STRAPS, RS_N };
static int restAt(float t, int id, const Look &L, float &on) {
  on = 0;
  const bool pockets = L.topT == 1 || L.topT == 2 || L.topT == 3 || L.topT == 5, free_ = !L.hold && !loaded(L);
  int may[RS_N], n = 0;
  if (pockets) may[n++] = RS_POCKETS, may[n++] = RS_POCKETS;
  if (free_) {
    if (!(L.wear & WR_CAMERA)) may[n++] = RS_FOLD;
    if (!(L.wear & (WR_POUCH | WR_BELT))) may[n++] = RS_CLASP;
    if (L.bag == 1) may[n++] = RS_STRAPS, may[n++] = RS_STRAPS;
    if (!L.bag) {
      may[n++] = RS_HIP;
      if (!L.fem || L.topT != 3) may[n++] = RS_HIPS;
      if (!L.fem && (L.age > .4f || L.topT == 4)) may[n++] = RS_BEHIND, may[n++] = RS_BEHIND;
    }
  }
  if (!n) return RS_HANG;
  const auto pick = [&](int i) {
    const float r = roll(id, i, 72);
    return r < .40f ? RS_HANG : may[(int)(n * roll(id, r < .82f ? 0 : i, 73))];  // what he usually does, or something else
  };
  int k;
  float left;
  const float s = stretch(t, id, 70, 24 + 14 * roll(id, 4, 50), .5f, k, &left);
  const int now = pick(k);
  on = (pick(k - 1) == now ? 1 : smooth(0, 1.6f, s)) * (pick(k + 1) == now ? 1 : smooth(0, 1.6f, left));
  return now;
}
// Lowers the hips until both feet are in reach: a leg that is too short would pull its foot along the ground. st: 0 standing, when no knee is quite straight.
static void inReach(BodyIn &b, float st) {
  const float most = lerp(.8450f, .8488f, st);
  float down = 0;
  for (int q = 0; q < 2; q++) {
    const vec3 d = b.pelvis + b.hipR * (q ? .095f : -.095f) - b.up * .03f - (q ? b.anR : b.anL);
    down = std::max(down, d.y - sqrtf(std::max(.01f, most * most - d.x * d.x - d.z * d.z)));
  }
  b.pelvis.y -= down;
}
static float armOut(const Look &L) { return .02f + .06f * (L.bulk - 1) + (L.topT == 5 ? .05f : L.topT == 3 ? .025f : 0) + (L.fem ? .015f : 0); }
void hangLoad(BodyIn &b, vec3 F, const Look &L) {
  const vec3 U{0, 1, 0}, out = cross(F, U);
  b.haR = shoulderAt(b, 1) + out * (.075f + armOut(L)) - U * .535f + F * .03f;
  b.elbR = -F - U * .35f + out * .35f;
  b.pmR = {};
}
BodyIn moveBody(vec3 p, float yaw, const Move &m, const Look &L, float tm, int id) {
  BodyIn b;
  const Gait g = gaitOf(L, id);
  const bool back = fabsf(m.dir) > 1.95f;
  const float dir = back ? wrapPi(m.dir + PI) : m.dir;
  const vec3 F = yawDir(yaw), U{0, 1, 0}, R_ = cross(F, U), D = yawDir(yaw + dir), H = yawDir(yaw + dir * .55f), HR = cross(H, U);
  b.shW = L.fem ? .158f : .185f;
  const float v = m.speed, st = smooth(.05f, .8f, v), rn = smooth(2.1f, 3.6f, v), sp = smooth(4.4f, 7.f, v), per = strideOf(v) / L.scale,
              cl = std::min(.62f * per, lerp(.84f, .92f, sp)), duty = cl / per, lat = lerp((L.fem ? .062f : .082f) * g.wide, .055f, rn), cr = m.crouch;
  // his phase counts metres, but he is drawn smaller or larger than life: hence L.scale
  float c0 = m.phase / TAU, cyc = c0 - floorf(c0);
  if (back) cyc = 1 - cyc;
  const float sw = cosf(TAU * cyc), sws = cosf(TAU * (cyc - g.lag)), swa = cosf(TAU * (cyc - g.lag - .015f)), roll = cosf(TAU * (cyc - .30f)), still = 1 - st,
              br = breathAt(tm, id) * g.breath, wt = standAt(tm, id).weight * still * (1 - m.steady) * (1 - .6f * cr);
  float hh = lerp(lerp(.950f, .914f, st), .900f - .008f * sp, rn) -
             st * lerp(.027f * g.bounce * cosf(2 * TAU * (cyc - .06f)), (.034f + .008f * sp) * cosf(2 * TAU * (cyc - duty * .5f)), rn) - .26f * cr -
             .05f * std::max(0.f, -m.acc);
  b.up = norm(U + F * (.05f * rn + .05f * sp + .12f * m.acc + .10f * cr) + R_ * (m.lean * .7f));
  b.pelvis = p + U * hh + HR * (.020f * st * (1 - .5f * rn) * roll) + F * (.02f * rn + .05f * m.acc - .06f * cr) + R_ * (m.lean * .22f + .038f * wt);
  b.hipR = norm(HR + H * (lerp(.13f, .24f, rn) * g.hips * st * sw + .06f * wt) + U * (.035f * g.hips * st * roll + .05f * wt));
  b.spine = norm(U + F * (.045f + .045f * st + .11f * rn + .10f * sp + .22f * m.acc + .42f * cr - .03f * L.belly + g.lean) + R_ * (m.lean * .9f - .040f * wt + g.rock * st * roll) -
                 F * (.006f * br * (1 - .7f * st)));
  b.shR = norm(R_ - F * (lerp(.16f, .34f, rn) * g.turn * st * sws + .035f * wt) - U * (.03f * wt));
  b.shrug = .0045f * br * (1 - .6f * rn);
  b.look = norm(F + U * (-.06f - .05f * sp + .05f * cr + g.chin * (1 - rn)) + R_ * (m.lean * .3f + .03f * st * cosf(TAU * (cyc - 2 * g.lag))));
  for (int q = 0; q < 2; q++) {
    const float o = q ? 1.f : -1.f, x1 = lerp(cl * .5f - .055f, cl * .42f, rn), x0 = x1 - cl;
    float c = cyc + (q ? 0 : .5f), x, pt, y = 0;
    c -= floorf(c);
    if (c < duty) {
      float k = c / duty;
      x = x1 - c * per;
      pt = lerp(.30f, .12f, rn) * smooth(.16f, 0, k) - .95f * powf(sat((k - .55f) / .45f), 1.4f);
    } else {
      float u = (c - duty) / (1 - duty), u2 = u * u, u3 = u2 * u, ms = lerp(-.28f, -.85f, rn);
      x = x0 * (2 * u3 - 3 * u2 + 1) + ms * (u3 - 2 * u2 + u) + x1 * (3 * u2 - 2 * u3) + ms * (u3 - u2);
      pt = lerp(-.95f, .30f, smooth(.05f, .80f, u));
      pt = lerp(pt, lerp(-1.35f, .12f, smooth(.25f, .85f, u)), rn);
      y = lerp(.045f * sinf(PI * u), lerp(.21f, .34f, sp) * sinf(PI * powf(u, .72f)), rn);
    }
    float side = lerp(.105f, lat, st);
    x = lerp(q ? -.05f : .06f, x, st);
    pt *= st;
    y *= st;
    vec3 d0 = norm(H + HR * (o * lerp(.26f, lerp(g.toes, .08f, rn), st))), d = d0 * cosf(pt) + U * sinf(pt), up = U * cosf(pt) - d0 * sinf(pt), at;
    float pv = pt < 0 ? .13f : -.06f;
    at = p + D * x + d0 * pv + HR * (o * side) + U * y;
    vec3 an = at - d * pv + up * ANKLE;
    (q ? b.anR : b.anL) = an;
    (q ? b.toeR : b.toeL) = an + d * .15f;
    (q ? b.upR : b.upL) = up;
    (q ? b.kneeR : b.kneeL) = H + HR * (o * .10f);
  }
  inReach(b, st);
  for (int q = 0; q < 2; q++) {  // arms swing against the legs; elbows fold as the pace rises
    const float o = q ? 1.f : -1.f, a = (q ? -swa : swa) * lerp(1.f, g.swing * (1 + o * g.skew), 1 - .4f * rn), fs = a * st, t = .5f + .5f * a;
    vec3 sh = shoulderAt(b, q), out = R_ * o;
    const float fat = armOut(L);
    vec3 w = F * (.055f + (fs > 0 ? .21f : .18f) * fs + .06f * cr) - U * (.525f - .075f * std::max(0.f, fs) - .03f * fabsf(fs)) +
             out * (.045f + fat - .03f * std::max(0.f, fs)),
         bk = lerp(F * -.17f - U * .31f + out * .07f, F * -.27f - U * .25f + out * .06f, sp),
         fw = lerp(F * .31f - U * .13f - out * .07f, F * .36f + U * .02f - out * .09f, sp), r = lerp(bk, fw, t) - U * (.07f * sinf(PI * t));
    vec3 fd = lerp(w, r, rn);
    (q ? b.haR : b.haL) = sh + fd;
    (q ? b.elbR : b.elbL) = F * lerp(-1.f, -.7f, rn) - U * lerp(.35f, .55f, rn) + out * .35f;
    if (rn > .5f) (q ? b.pmR : b.pmL) = restPalm(norm(fd + F * .3f), F, b.spine, q) * .105f;
  }
  return b;
}
Skel sized(Skel k, vec3 p, float s) {
  if (s != 1)
    for (auto &q : k.j) q = p + (q - p) * s;
  return k;
}  // a taller or shorter person, feet on the same spot

// ---- pedestrians ----
// Pose from a walk phase. react throws the hands up (0..1), cheer celebrates, sit folds the legs.
Skel walkSkelImpl(vec3 p, float yaw, float phase, float speed, float react, float cheer, bool sit, const Look &L, int seed, float seatGroundY, const Manner &how) {
  const float tm = how.t < 0 ? gTime : how.t;
  if (speed > 2.1f && !sit) {
    Move m;
    m.phase = phase;
    m.speed = speed;
    return sized(solveBody(moveBody(p, yaw, m, L, tm, seed)), p, L.scale);
  }  // running people: see strideOf for the phase
  BodyIn b;
  const Gait g = gaitOf(L, seed);
  const vec3 F = yawDir(yaw), U{0, 1, 0}, R_ = cross(F, U);
  const float st = sit ? 0 : smooth(.05f, .7f, speed), idle = 1 - st, sc = L.scale;
  b.shW = L.fem ? .158f : .185f;
  // a planted foot travels back exactly as fast as the body moves on; the steps are those of somebody of scale 1, and grow or shrink with him afterwards
  const float per = how.cycle > 0 ? how.cycle / sc : TAU / 4.75f, duty = .62f, c0 = phase / TAU;
  const float cyc = c0 - floorf(c0), sw = cosf(TAU * cyc), sws = cosf(TAU * (cyc - g.lag)), swa = cosf(TAU * (cyc - g.lag - .015f)), over = cosf(TAU * (cyc - .30f)),
              brisk = lerp(.72f, 1.12f, sat((speed - .8f) / 1.f));  // over: 1 when the hips are over the right foot
  const float lat = (L.fem ? .062f : .082f) * g.wide, br = breathAt(tm, seed) * g.breath, calm = 1 - sat(react);
  cheer = sat(cheer * 1.8f);
  const Stand stand = sit ? Stand() : standAt(tm, seed);
  float head, nod, chest;
  glanceAt(tm, seed, head, nod, chest);
  const float look = (1 - .72f * st) * calm * (1 - .8f * how.heed), wt = idle * stand.weight * (1 - cheer), beat = sinf((tm + seed * 1.7f) * 8.5f);
  head *= look, nod *= look;
  chest = chest * look * (1 - .3f * st) + .28f * clampf(how.gaze, -.9f, .9f) * calm;
  float hh = lerp(.948f, .913f - .027f * g.bounce * cosf(2 * TAU * (cyc - .06f)), st) - .085f * react;
  hh -= cheer * (.045f + .035f * beat);
  b.up = U;
  b.pelvis = p + U * hh + R_ * (.020f * st * over * lerp(1.f, g.wide, .5f) + .042f * wt) - F * (react * .10f - .01f * st - .022f * idle);
  b.hipR = norm(R_ + F * (.13f * g.hips * st * sw + .08f * wt - .25f * chest * idle) + U * (.035f * g.hips * (L.fem ? 1.25f : 1.f) * st * over + .062f * wt));
  b.spine = norm(U + F * (.045f + .045f * st + g.lean - .03f * L.belly - react * .22f + cheer * .02f - .008f * br * (1 - .6f * st)) +
                 R_ * (g.rock * st * over - .048f * wt));
  b.shR = norm(R_ - F * (.16f * g.turn * brisk * st * sws + .05f * wt + chest) - U * (.035f * wt + .012f * st * over));
  b.shrug = .006f * br * (1 - .5f * st) + .02f * sat(react);
  b.look = norm(F + U * (-.06f + react * .05f + nod + g.chin + .010f * st * cosf(2 * TAU * (cyc - .10f))) + R_ * (head + .03f * st * cosf(TAU * (cyc - 2 * g.lag))));
  if (sit) {
    float gy = std::max(seatGroundY, p.y - .52f) - p.y;
    b.pelvis = p + U * .115f - F * .02f;
    b.spine = norm(U + F * (.22f + .5f * g.lean - .010f * br) + R_ * (.05f * stand.weight));
    b.hipR = R_;
    b.shR = norm(R_ - F * (.8f * chest));
    for (int q = 0; q < 2; q++) {
      float o = q ? 1.f : -1.f;
      vec3 a = p + F * (.44f - .06f * q) + R_ * (o * .13f) + U * (gy + ANKLE);
      (q ? b.anR : b.anL) = a;
      (q ? b.toeR : b.toeL) = a + norm(F + R_ * (o * .25f)) * .15f;
      (q ? b.kneeR : b.kneeL) = U + F * .4f + R_ * (o * .15f);
    }
  } else {
    for (int q = 0; q < 2; q++) {
      float o = q ? 1.f : -1.f, c = cyc + (q ? 0 : .5f);
      c -= floorf(c);
      const float x1 = duty * per * .5f - .055f, x0 = x1 - duty * per, heel = .30f * g.heel, push = .95f * g.push;
      float x, pt, y = 0;
      if (c < duty) {
        x = x1 - c * per;
        pt = heel * smooth(.125f, 0, c) - push * powf(sat((c - .36f) / (duty - .36f)), 1.4f);
      } else {
        float u = (c - duty) / (1 - duty), u2 = u * u, u3 = u2 * u, ms = -.28f;
        x = x0 * (2 * u3 - 3 * u2 + 1) + ms * (u3 - 2 * u2 + u) + x1 * (3 * u2 - 2 * u3) + ms * (u3 - u2);
        pt = lerp(-push, heel, smooth(.05f, .80f, u));
        y = .045f * sinf(PI * u);
      }
      // standing: feet as he likes them, moved a little now and then
      const float own = (L.fem ? .085f : .105f) * lerp(1.f, g.wide, .6f), side = lerp(own + stand.side[q], lat, st), rx = -.10f * react * q + .03f * react * !q;
      x = lerp((o == g.lead ? .045f + .5f * fabsf(g.skew) : -.015f) + stand.x[q] + rx * 2, x, st);
      pt *= st;
      y = lerp(stand.lift[q], y, st);
      vec3 d0 = norm(F + R_ * (o * lerp(.14f + g.toes + stand.turn[q], g.toes, st))), d = d0 * cosf(pt) + U * sinf(pt), up = U * cosf(pt) - d0 * sinf(pt);
      float pv = pt < 0 ? .13f : -.06f;
      vec3 at = p + F * x + d0 * pv + R_ * (o * side) + U * y, an = at - d * pv + up * ANKLE;
      (q ? b.anR : b.anL) = an;
      (q ? b.toeR : b.toeL) = an + d * .15f;
      (q ? b.upR : b.upL) = up;
      (q ? b.kneeR : b.kneeL) = F + R_ * (o * (.06f + .5f * g.toes));
    }
    inReach(b, st);
  }
  const vec3 nk = norm(b.spine + U * .5f), ch = b.pelvis + b.spine * .36f + nk * .085f, hd = b.pelvis + b.spine * .36f + U * .305f + F * .03f;
  const float fat = armOut(L), girth = .045f * L.belly + .04f * L.paunch + (L.topT == 5 ? .03f : L.topT == 0 ? .05f * std::max(0.f, L.baggy - 1.05f) : 0);
  float rest = 0;
  const int kind = sit ? (int)RS_HANG : restAt(tm, seed, L, rest);
  rest *= smooth(1.1f, .05f, speed) * (kind == RS_POCKETS ? 1 : 1 - how.busy);
  // some keep their hands in the pockets of the jacket, walking or not
  const bool pocket = !sit && (L.topT == 1 || L.topT == 5) && !L.bag && !L.hold && roll(seed, 5, 50) < .45f;
  const float in = pocket ? 1 : kind == RS_POCKETS ? rest : 0;
  b.girth = 1 - .7f * in * (1 - sat(react * 2)) * (1 - cheer);  // nothing keeps them out of the cloth then
  for (int q = 0; q < 2; q++) {
    const float o = q ? 1.f : -1.f, a = (q ? -swa : swa) * g.swing * brisk * (1 + o * g.skew);
    const bool load = q && loaded(L);
    vec3 sh = shoulderAt(b, q), out = R_ * o, h, pm{}, el = -F - U * .35f + out * .35f;
    float fs = a * st;
    h = sh + F * (.055f + .05f * g.bend * st + (fs > 0 ? .21f : .18f) * fs) - U * (.525f - .045f * g.bend * st - .075f * std::max(0.f, fs) - .03f * fabsf(fs)) +
        out * (.045f + g.apart + fat - .03f * std::max(0.f, fs));
    if (sit) {
      h = b.pelvis + F * .33f + out * .11f + U * .10f;
      el = -F * .3f - U + out * .5f;
      pm = -U * .07f;
    }
    const vec3 own = restPalm(norm(h - sh + F * .10f), F, b.spine, q) * .07f;
    const auto put = [&](vec3 to, vec3 pole, vec3 palm, float w) {
      if (w <= 0) return;
      const vec3 was = len(pm) > .01f ? pm : own;
      h = lerp(h, to, w);
      el = lerp(norm(el), norm(pole), w);
      pm = norm(lerp(was, palm, w)) * lerp(len(was), len(palm), w);
    };
    if (!load && in > 0) put(b.pelvis + out * (.122f + .6f * fat) + F * .012f + U * .030f, out - F * .75f, norm(-out - F * .5f) * .07f, in);
    switch (kind) {
      case RS_FOLD:
        put(q ? ch - R_ * .115f + F * (.185f + girth) - U * .145f : ch + R_ * .085f + F * (.165f + girth) - U * .205f, -U + out * .7f + F * .1f, -F * .07f, rest);
        break;
      case RS_HIP:
        if (o == g.lead) break;
        [[fallthrough]];
      case RS_HIPS:
        put(b.pelvis + out * (.19f + .5f * girth) + U * .07f + F * .04f, out - F * .5f, -out * .07f, rest);
        break;
      case RS_CLASP:  // one hand holds the other in front of him
        put(b.pelvis + F * (.235f + 1.3f * girth + (q ? .02f : 0)) + out * .025f - U * (.045f + (q ? 0 : .03f)), out - F * .2f - U * .2f, norm(-F - out * .5f) * .07f, rest);
        break;
      case RS_BEHIND:  // or behind his back
        put(b.pelvis - F * (.205f + (q ? .02f : 0) + (L.topT == 3 || L.topT == 5 ? .03f : 0)) + out * .02f - U * (.02f + (q ? 0 : .03f)), out - F * .5f - U * .2f, norm(F - out * .5f) * .07f, rest);
        break;
      case RS_STRAPS:  // of the rucksack
        put(sh - out * .035f + F * .150f - U * .150f, -U + out * .45f - F * .2f, norm(-F - out * .4f) * .095f, rest);
        break;
      default:
        break;
    }
    if (L.hold == 1 && !q) {
      h = hd - R_ * .120f + F * .045f - U * .070f;
      pm = R_ * .075f - U * .01f;
      el = -U - R_ * .25f + F * .85f;
    }
    if (L.hold == 2 && !q) {
      h = ch - R_ * .13f + F * (.20f + .01f * sws * st) - U * .16f;
      pm = R_ * .07f;
      el = -U - R_ * .3f - F * .3f;
    }
    if (load) {
      h = sh + out * (.075f + fat) - U * .535f + F * (.03f + .06f * fs);
    }
    if (react > .02f) {
      float k = smooth(0, .8f, react) * (load ? .25f : 1);
      h = lerp(h, sh + F * .33f + U * (.06f + .05f * o) + out * .06f, k);
      if (k > .5f) pm = norm(F + U * .25f) * .07f;
      el = lerp(el, -U + out * .8f, k);
    }
    if (cheer > .02f) {
      vec3 t;
      int v = seed % 3;
      if (v == 0) {
        t = sh + U * (.44f + .05f * beat) + out * (.16f + .04f * beat) + F * .10f;
        if (cheer > .5f) pm = F * .07f;
      } else if (v == 1) {
        t = ch + F * .33f - U * .03f + out * (.035f + .10f * sat(sinf((tm + seed * 1.7f) * 21) * .8f + .4f));
        if (cheer > .5f) pm = -out * .07f;
      } else if (q) {
        t = sh + U * (.42f + .08f * beat) + F * .14f + out * .05f;
        if (cheer > .5f) pm = -out * .12f;
      } else
        t = lerp(h, sh + F * .20f - U * .30f, .6f);
      if (load) {
        t = h;
        pm = {};
      }
      h = lerp(h, t, cheer);
      el = lerp(el, F * .25f + out - U * .4f, cheer);
    }
    (q ? b.haR : b.haL) = h;
    (q ? b.elbR : b.elbL) = el;
    (q ? b.pmR : b.pmL) = pm;
  }
  return sized(solveBody(b), p, sc);
}
// Wardrobe: a character type first, then colours and extras that suit it.

// Someone dressed for a job. Police wear a uniform of our own: dark blue, peaked cap, brass shield, blue and gold shoulder patch.
Look roleLook(int role, Rng &r) {
  Look l = citizenLook(r);
  auto pk = [&](std::initializer_list<unsigned> c) { return rgb(c.begin()[r.i((int)c.size())]); };
  const bool man = !l.fem;
  if (role == RL_ANY) return l;
  l.bag = l.hold = l.hatT = 0;
  l.phones = l.open = l.stripes = l.skirt = l.capBack = false;
  l.longS = true;
  l.sole = rgb(0x141210);
  if (man && l.hairT == 2) l.hairT = 0;
  const int hair = man ? (l.hairT == 6 ? 0 : l.hairT) : 9;
  switch (role) {
    case RL_COP:
      l.topT = 2;
      l.top = rgb(0x18213a);
      l.pants = rgb(0x141a2c);
      l.baggy = 1.14f;
      l.shoeT = 1;
      l.shoe = rgb(0x111114);
      l.hatT = 6;
      l.hat = rgb(0x18213a);
      l.wear = WR_BELT | WR_BADGE | WR_PATCH;
      l.beard = l.beard == 2 ? 0 : l.beard;
      l.hairT = hair;
      l.glasses = r.chance(.25f);
      l.belly = man && r.chance(.3f) ? r.r(.3f, .8f) : 0;
      break;
    case RL_WORKER:
      l.topT = r.chance(.5f) ? 0 : 1;
      l.top = pk({0x6a6f78, 0x4a5d80, 0x7a6a4a, 0x35533a});
      l.top2 = l.top * .8f;
      l.pants = pk({0x3b4d6e, 0x7a5f3a, 0x4a4434});
      l.baggy = 1.35f;
      l.shoeT = 2;
      l.shoe = rgb(0xa8743a);
      l.hatT = 7;
      l.hat = pk({0xd8a818, 0xd8d8d2, 0xc8641c, 0x2f62a8});
      l.wear = WR_VEST;
      l.hairT = hair;
      break;
    case RL_TOURIST:
      l.topT = r.chance(.3f) ? 6 : 0;
      l.longS = false;
      l.top = pk({0xc2703a, 0x3f8aa8, 0xb84a52, 0x5a9a5e, 0xc2a83a, 0x8a5aa0, 0xb8b4a8});
      l.pants = pk({0xa8946a, 0x8a8468, 0x5a6d8e});
      l.baggy = 1.25f;
      l.wear = WR_CAMERA | (r.chance(.6f) ? WR_POUCH : 0) | (r.chance(.6f) && l.topT == 0 ? WR_SHORTS : 0);
      l.shoeT = 0;
      l.shoe = rgb(0xd8d4ca);
      l.sole = rgb(0xd0ccc0);
      l.hatT = r.chance(.4f) ? 3 : r.chance(.5f) ? 2 : 0;
      l.hat = pk({0xb8ac8a, 0xb84a52, 0x3f6a9a});
      l.bag = r.chance(.4f) ? 1 : 0;
      l.glasses = r.chance(.4f);
      if (man) {
        l.belly = r.r(.2f, .9f);
        l.bulk = r.r(1, 1.15f);
      }
      break;
    case RL_COOK:
      l.topT = 2;
      l.top = rgb(0xb8b4aa);
      l.pants = pk({0x3a3d46, 0x26282e});
      l.trim = pk({0xd2cec4, 0x2a2d35, 0x5a1c20});
      l.baggy = 1.25f;
      l.shoeT = 1;
      l.shoe = rgb(0x17171a);
      l.hatT = r.chance(.6f) ? 8 : 0;
      l.hat = rgb(0xc0bcb2);
      l.wear = WR_APRON;
      l.hairT = hair;
      break;
    case RL_NURSE:
      l.topT = 0;
      l.longS = r.chance(.4f);
      l.top = pk({0x3a7f86, 0x4a78a8, 0x8a5a86, 0x4a8a6a});
      l.top2 = rgb(0xb0aca2);
      l.pants = l.top;
      l.baggy = 1.22f;
      l.shoe = rgb(0xc8c4ba);
      l.sole = rgb(0xc0bcb2);
      l.wear = WR_BADGE;
      l.hairT = hair;
      break;
    case RL_DOORMAN:
      l.topT = 3;
      l.top = pk({0x5a1a20, 0x1c2a4a, 0x23402f});
      l.pants = rgb(0x17181c);
      l.baggy = 1.1f;
      l.shoeT = 1;
      l.shoe = rgb(0x111114);
      l.hatT = 6;
      l.hat = l.top;
      l.wear = WR_BRASS;
      l.hairT = hair;
      break;
    case RL_COURIER:
      l.topT = r.chance(.5f) ? 2 : 0;
      l.top = pk({0x2f6a4a, 0x8a3a1c, 0x3a4a7a});
      l.top2 = l.top;
      l.pants = l.topT ? l.top * .7f : rgb(0x26282e);
      l.baggy = 1.2f;
      l.shoe = rgb(0x26262a);
      l.hatT = 2;
      l.hat = l.top;
      l.bag = 4;
      l.bagC = pk({0xc07a1c, 0x24262c, 0x8a2a26});
      l.wear = l.topT ? 0 : WR_SHORTS;
      break;
    default:
      l.topT = 0;
      l.longS = true;
      l.top = pk({0xb0aca2, 0x8aa0b8, 0xb09a9a, 0x9a9ab0});
      l.top2 = l.top;
      l.pants = pk({0x26282e, 0x343841, 0x4a4434});
      l.trim = pk({0x8c1f26, 0x1f3f7d, 0x2f5a44, 0x6a4a1c});
      l.baggy = 1.1f;
      l.shoeT = 1;
      l.shoe = rgb(0x1a1614);
      l.wear = WR_TIE;
      l.hold = r.chance(.3f) ? 1 + r.i(2) : 0;
      l.bag = r.chance(.3f) ? 3 : 0;
      l.bagC = rgb(0x2a1a12);
      l.hairT = hair;
      break;
  }
  faceOf(l);
  return l;
}
void faceOf(Look &l) {
  uint32_t h = 2166136261u;
  auto add = [&](float v) { h = (h ^ (uint32_t)(int)(v * 4096)) * 16777619u; };
  for (vec3 c : {l.skin, l.hair, l.top, l.pants, l.shoe}) add(c.x), add(c.y), add(c.z);
  for (float v : {l.scale, l.bulk, l.baggy, l.belly}) add(v);
  add(l.hairT + 16 * l.beard + 64 * l.hatT);
  Rng r(h);
  auto pk = [&](std::initializer_list<unsigned> c) { return rgb(c.begin()[r.i((int)c.size())]); };
  const float light = dot(l.skin, vec3{.3f, .5f, .2f}), pale = std::min(l.hair.x, std::min(l.hair.y, l.hair.z));
  l.face = r.i(8);
  l.age = pale > .25f ? r.r(.55f, 1.f) : l.hairT == 8 ? r.r(.35f, .8f) : l.hairT == 6 ? r.r(0, .3f) : .7f * powf(r.f(), 1.4f);
  Rng t(h ^ 0x5bd1e995u);  // everything below that is not drawn from r came later, and must not move r on
  if (pale <= .25f && l.hairT != 6 && l.hairT != 7 && t.chance(.16f)) l.age = t.r(.50f, 1.f);
  l.cut = r.i(12);
  if (l.fem && l.hairT == 5 && l.age < .6f) l.cut = r.i(3);
  if (l.hairT == 0 && l.age > .5f) l.cut = 2 * r.i(2);
  if (l.hairT == 8) l.cut = l.age > .55f && r.chance(.45f);
  const float blue = light > .47f ? .22f + .5f * sat((l.hair.x - .2f) * 3) : light > .38f ? .06f : .01f, u = r.f();
  l.eye = u < blue ? pk({0x5f7686, 0x6e7a7c, 0x5d6a4a, 0x73868e}) : u < blue + .15f ? pk({0x6a4d26, 0x5e5230}) : pk({0x3e2716, 0x4a2f1a, 0x33200f, 0x57381d});
  const float s = r.f();
  l.specs = l.wear & WR_BELT ? (s < .4f ? SP_AVIATOR : SP_WIRE) : s < .34f ? SP_WIRE : s < .50f ? SP_ROUND : s < (l.age > .6f ? .62f : .80f) ? SP_PLASTIC : s < .87f ? SP_LARGE : s < .95f ? SP_SUN : SP_AVIATOR;
  const auto spread = [&] { return clampf((t.f() + t.f() + t.f() - 1.5f) * 1.1f, -1, 1); };
  l.broad = spread() + (l.fem ? 0 : .15f);
  l.seat = spread() + (l.fem ? .30f + .3f * l.age : -.2f);
  const float stout = t.f(), old = smooth(.35f, .65f, l.age), dyed = t.f(), g = t.r(.55f, 1.15f);
  l.paunch = l.belly == 0 && !(l.wear & WR_BRASS) && stout < .08f + .20f * old ? t.r(.12f, l.fem ? .35f : .55f) : 0;
  l.grey = pale > .25f || (l.fem && dyed < .5f) ? 0 : sat(smooth(.40f, .90f, l.age) * g);
  const float deep = t.r(light < .25f ? .94f : .88f, light < .25f ? 1.20f : 1.09f), warm = t.r(-.035f, .035f);
  l.tone = vec3{1 + warm * .5f, 1, 1 - warm * 1.6f} * deep;
  const float k = t.f(), q = t.f();
  l.calm = l.wear & (WR_BELT | WR_BRASS) ? .92f : q < .16f ? .95f : lerp(.30f, .72f, k);
}
// Colours as they are worn: the look keeps its own, so that whatever is worked out from them stays the same.
static vec3 quiet(vec3 c, float k) {
  const float hi = std::max(c.x, std::max(c.y, c.z)), lo = std::min(c.x, std::min(c.y, c.z)), l = dot(c, vec3{.21f, .72f, .07f}), s = (hi - lo) / std::max(hi, 1e-4f);
  if (s > .36f) {  // less of a dye, not less light
    const float want = .36f + (s - .36f) * k;
    c = vec3{l, l, l} + (c - vec3{l, l, l}) * (want * l / std::max(1e-5f, hi - lo - want * (hi - l)));
  }
  return c * (1 - .24f * (1 - k) * smooth(.25f, .65f, l));
}
static void dress(Look &l) {
  const bool bare = l.trim.x == l.skin.x && l.trim.y == l.skin.y;
  for (vec3 *c : {&l.top, &l.top2, &l.pants, &l.hat, &l.bagC, &l.trim}) *c = quiet(*c, l.calm);
  l.skin = l.skin * l.tone;
  if (bare) l.trim = l.skin;
  l.hair = lerp(l.hair, vec3{.56f, .553f, .545f}, l.grey);
  l.belly += l.paunch;
}
// Anybody in the street: mostly private people, now and then somebody at work.
static vec3 worn(vec3 c) {
  const float L = dot(c, vec3{.21f, .72f, .07f});
  return lerp(vec3{1.02f, 1, .95f} * L, c, .62f) * (L > .30f ? .30f / L + (1 - .30f / L) * .6f : 1.f);
}  // dye that has seen the wash: a street full of people stays quieter than the player and the signs
Look randomLook(Rng &r) {
  float k = r.f();
  Look l = k > .30f ? citizenLook(r)
                    : roleLook(k < .11f    ? RL_TOURIST
                               : k < .17f  ? RL_CLERK
                               : k < .21f  ? RL_WORKER
                               : k < .24f  ? RL_COURIER
                               : k < .27f  ? RL_NURSE
                               : k < .285f ? RL_COOK
                                           : RL_DOORMAN,
                               r);
  for (vec3 *c : {&l.top, &l.top2, &l.pants, &l.hat, &l.bagC}) *c = worn(*c);
  faceOf(l);
  return l;
}
Look citizenLook(Rng &r) {
  auto pk = [&](std::initializer_list<unsigned> c) { return rgb(c.begin()[r.i((int)c.size())]); };
  Look l;
  int sk = r.i(9);
  static const unsigned skin[] = {0xb58666, 0xa2714f, 0x8a5c3d, 0x6a4128, 0x503020, 0xaa7a56, 0x432a1c, 0xbd8f70, 0xb08062};
  l.skin = rgb(skin[sk]);
  bool dark = sk == 3 || sk == 4 || sk == 6;
  l.hair = dark ? pk({0x14100e, 0x1c1411}) : pk({0x1a1210, 0x2c1c12, 0x4a2f1a, 0x8a5f2c, 0x5c2a18});
  l.hat = pk({0x1f3f7d, 0xa82626, 0x202024, 0xc09a34, 0x35533a, 0x5a5e66});
  l.trim = rgb(0xd8d4c8);
  l.shoe = pk({0xd8d4ca, 0x26262a, 0x8a8c90});
  l.bagC = pk({0x24262c, 0x1f3a5c, 0x7a2420, 0x4a4a34});
  l.scale = r.r(.95f, 1.05f);
  l.bulk = r.r(.94f, 1.10f);
  l.hairT = dark ? (r.chance(.25f) ? 2 : r.chance(.3f) ? 7 : r.chance(.4f) ? 3 : 0) : (r.chance(.25f) ? 6 : 0);
  l.beard = r.chance(.2f) ? 1 : r.chance(.15f) ? 2 : r.chance(.35f) ? 3 : 0;
  const vec3 denim = pk({0x3b4d6e, 0x2a3650, 0x47597a, 0x5a6d8e});
  switch (r.i(10)) {
    case 0:
      l.topT = 5;
      l.top = pk({0xb0281f, 0x1b1c22, 0xc07a1c, 0x24407a, 0x8d9096, 0x2f5a44});
      l.pants = denim;
      l.baggy = r.r(1.45f, 1.6f);
      l.shoeT = 2;
      l.shoe = rgb(0xb07a3c);
      l.sole = rgb(0x6a4a2c);
      l.hatT = r.chance(.6f) ? 1 : r.chance(.5f) ? 2 : 0;
      l.bulk += .04f;
      break;  // puffer, denim, boots
    case 1:
      l.topT = 6;
      l.top = pk({0x16376e, 0x7c1a24, 0x1a1a1e, 0x1f5c3c, 0x6a6f78});
      l.pants = r.chance(.7f) ? l.top : rgb(0x1a1a1e);
      l.stripes = true;
      l.baggy = 1.3f;
      l.shoe = rgb(0xe2ded4);
      l.phones = r.chance(.4f);
      l.hatT = l.phones ? 0 : r.chance(.5f) ? 2 : 3;
      break;  // tracksuit
    case 2:
    case 3:
      l.topT = r.chance(.65f) ? 4 : 3;
      l.top = l.topT == 4 ? pk({0x23262f, 0x343841, 0x3b332c, 0x1f2a40}) : pk({0x8a6f4c, 0x26282e, 0x4a4f5a});
      l.pants = l.topT == 4 ? l.top : rgb(0x24262c);
      l.trim = pk({0x8c1f26, 0x1f3f7d, 0xb08a2c, 0x2f5a44});
      l.baggy = 1.12f;
      l.shoeT = 1;
      l.shoe = pk({0x1a1614, 0x3a2416});
      l.sole = rgb(0x120f0d);
      l.bag = r.chance(.6f) ? 3 : 0;
      l.bagC = pk({0x2a1a12, 0x15151a, 0x5a3a20});
      l.hatT = r.chance(.25f) ? 4 : 0;
      l.hat = l.top * .9f;
      l.hairT = r.chance(.4f) ? 8 : dark ? 3 : 0;
      if (r.chance(.5f)) {
        l.hair = pk({0x77736c, 0x9a968e, 0x4a4643});
        l.belly = r.r(.3f, .9f);
      }
      l.glasses = r.chance(.35f);
      l.hold = l.bag == 3 || r.chance(.4f) ? 0 : 1;
      if (l.bag == 3 && r.chance(.35f)) l.hold = 1;
      break;  // business
    case 4:
      l.topT = 1;
      l.top = pk({0x6a6f78, 0x22242a, 0x7a2424, 0x27405e, 0x3d5a3f, 0xa8752c});
      l.pants = r.chance(.5f) ? denim : pk({0x7a6a4a, 0x3a3d33, 0x26282e});
      l.baggy = 1.5f;
      l.bag = r.chance(.6f) ? 1 : 0;
      l.phones = r.chance(.35f);
      l.hatT = l.phones ? 0 : r.chance(.35f) ? 5 : r.chance(.4f) ? 2 : 0;
      if (l.hatT == 5) l.hat = l.top;
      l.capBack = r.chance(.4f);
      break;  // hoodie
    case 5:
      l.topT = 2;
      l.open = true;
      l.top = pk({0x4a5d80, 0x6a4526, 0x1c1c20, 0x6b2a22, 0x4d5636});
      l.top2 = pk({0xb8b2a4, 0x9c9a94, 0x8a2a26, 0x30333c});
      l.pants = r.chance(.6f) ? pk({0x2a3650, 0x26282e}) : pk({0x7a6a4a, 0x3a3d33});
      l.baggy = r.r(1.15f, 1.45f);
      l.hatT = r.chance(.3f) ? 2 : 0;
      l.hold = r.chance(.35f) ? 2 : 0;
      break;  // open jacket
    case 6:
      l.longS = r.chance(.4f);
      l.top = pk({0x8c2a2a, 0x2c4a78, 0x3a6a4c, 0xb07a24, 0x6a6f78, 0x5a3a6a});
      l.top2 = pk({0xa8a496, 0x26282e});
      l.pants = r.chance(.6f) ? denim : rgb(0x7a6a4a);
      l.baggy = r.r(1.35f, 1.6f);
      l.hatT = r.chance(.5f) ? 2 + r.i(2) : 0;
      l.capBack = r.chance(.5f);
      l.phones = !l.hatT && r.chance(.3f);
      break;  // tee and baggy jeans
    case 7:
      l.topT = 3;
      l.fem = true;
      l.top = pk({0x7c2028, 0x2a2c34, 0x9a7c54, 0x51604a, 0x5b3a55});
      l.pants = pk({0x26282e, 0x2a3650});
      l.baggy = 1.1f;
      l.shoeT = 2;
      l.shoe = pk({0x2a1a12, 0x17171a});
      l.sole = rgb(0x120f0d);
      l.bag = r.chance(.5f) ? 2 : 4;
      l.bagC = l.bag == 2 ? pk({0xb08a5a, 0xc8c2b2, 0xa83a4c}) : pk({0x5a2a1a, 0x17171a, 0x8a5a2c});
      break;  // woman in a long coat
    case 8:
      l.fem = true;
      l.skirt = true;
      l.topT = r.chance(.5f) ? 2 : 0;
      l.longS = true;
      l.top = pk({0x9c3040, 0x2f5a78, 0xa8926a, 0x3a3d46, 0x6b4a72});
      l.top2 = l.top;
      l.pants = pk({0x26282e, 0x5a2a30, 0x34507a, 0x6b5a3a});
      l.trim = r.chance(.5f) ? l.skin : pk({0x1c1a1e, 0x3a2c2c});
      l.shoeT = 1;
      l.shoe = pk({0x17171a, 0x5a2420});
      l.sole = rgb(0x120f0d);
      l.bag = r.chance(.6f) ? 4 : 2;
      l.bagC = pk({0x6a2a20, 0x17171a, 0xa07a4a});
      break;  // skirt
    default:
      l.fem = true;
      l.topT = r.chance(.4f) ? 1 : r.chance(.5f) ? 5 : 0;
      l.top = pk({0xc25a78, 0x4a8a96, 0x8c2a2a, 0x8d9096, 0x5a4a8a, 0x26282e});
      l.pants = pk({0x4c638e, 0x2a3650, 0x26282e});
      l.baggy = r.r(1.05f, 1.3f);
      l.shoe = pk({0xd8d4ca, 0x26262a});
      l.bag = r.chance(.35f) ? 1 : r.chance(.4f) ? 4 : 0;
      l.hold = l.bag != 1 && r.chance(.4f) ? 1 + r.i(2) : 0;
      l.hatT = r.chance(.2f) ? 1 : 0;
      break;
  }  // woman in jeans
  if (l.fem) {
    l.beard = 0;
    l.bulk = r.r(.90f, 1.04f);
    l.scale = r.r(.90f, .98f);
    l.belly = 0;
    static const int HF[] = {1, 1, 4, 5, 9, 2, 1, 5};
    l.hairT = HF[r.i(8)];
    if (l.hairT == 2 && !dark) l.hairT = 1;
    if (l.hatT == 5) l.hatT = 0;
    if (l.hatT) l.hairT = 1;
  } else if (l.topT != 4 && l.topT != 3 && r.chance(.18f)) {
    l.belly = r.r(.6f, 1.1f);
    l.bulk = r.r(1.12f, 1.22f);
  }
  if ((l.topT == 3 || (l.topT == 2 && !l.open)) && r.chance(.45f)) {
    l.wear |= WR_SCARF;
    l.top2 = pk({0x9c3040, 0xb0a890, 0x34507a, 0x6a6f3a, 0x8a5a86, 0xb07a24});
  }
  faceOf(l);
  return l;
}
Look skaterLook(PlayerOutfit o) {
  Look l;
  l.hero = true;
  l.skin = rgb(0xb67f5a);
  l.outfit = o;
  auto dye = [&](int i){ return rgb(Outfits::colors[o.color[i]]); };
  l.top = dye(0);
  l.top2 = rgb(0x7c786e);
  l.longS = !o.style[0];
  l.pants = dye(1);
  l.shoe = dye(2);
  l.sole = rgb(0xcfcabd);
  l.trim = rgb(0xc9c4b6);
  l.hair = rgb(0x2c1c12);
  static constexpr int hats[] = {0,1,2,2,3,1}, tops[] = {0,0,1,2,6,5}, shoes[] = {0,3,4,5,6};
  static constexpr float width[] = {1.55f,1.f,1.39f,1.16f,1.5f};
  l.hat = o.color[3] == 10 ? rgb(0xb02a1c) : dye(3);  // original red knit
  l.hatT = hats[o.style[3]];
  l.capBack = o.style[3] == 3;
  l.topT = tops[o.style[0]];
  if (l.topT == 2) l.top2 = rgb(0xe9dabc);
  l.shoeT = shoes[o.style[2]];
  if (l.shoeT == 6) l.sole = rgb(0x49332a);
  if (l.shoeT == 5) l.sole = rgb(0xe5e4d9);
  l.baggy = width[o.style[1]];
  l.stripes = o.style[1] == 3;
  if (o.style[1] == 4) l.wear |= WR_SHORTS;
  l.beard = 3;
  l.face = FC_DEX;
  l.age = .1f;
  l.cut = 3;
  l.eye = rgb(0x5a4526);
  return l;
}
// ---- keyframed poses -----------------------------------------------------------
// A clip is a table of keys. The body is described in its own frame: x forward, y up, z outwards on either side; metres and radians.
static const PoseKey CK_JAB[] = {
    {{0, 0, .87f, .05f, .10f, 0, .15f, .25f, .16f, 0, .10f, 0, -.18f, 0, .13f, -.2f, .24f, -.06f, -.05f, .17f, -.09f, -.07f, -.02f}},
    {{.09f, .06f, .86f, .08f, .10f, 0, -.05f, -.55f, .22f, 0, .10f, 0, -.18f, 0, .13f, -.35f, .53f, .03f, -.10f, .16f, -.06f, -.08f, 0}},
    {{.15f, .06f, .86f, .08f, .10f, 0, -.05f, -.50f, .22f, 0, .10f, 0, -.18f, 0, .13f, -.35f, .51f, .02f, -.10f, .16f, -.06f, -.08f, 0}},
    {{.32f, .02f, .87f, .05f, .10f, 0, .10f, .20f, .18f, 0, .10f, 0, -.18f, 0, .13f, -.2f, .24f, -.06f, -.05f, .17f, -.09f, -.07f, -.02f}}};
static const PoseKey CK_CROSS[] = {
    {{0, .02f, .87f, .05f, .10f, 0, .10f, .20f, .18f, 0, .10f, 0, -.18f, 0, .13f, -.2f, .24f, -.06f, -.05f, .17f, -.09f, -.07f, -.02f}},
    {{.05f, .02f, .86f, .04f, .08f, 0, -.15f, -.15f, .20f, 0, .10f, 0, -.18f, 0, .13f, -.2f, .22f, -.05f, -.05f, .05f, -.12f, .02f, -.02f}},
    {{.13f, .12f, .85f, .12f, .14f, 0, .55f, .80f, .24f, 0, .10f, 0, -.14f, 0, .12f, -.75f, .18f, -.08f, -.06f, .54f, .04f, -.16f, 0}},
    {{.19f, .12f, .85f, .12f, .14f, 0, .55f, .74f, .24f, 0, .10f, 0, -.14f, 0, .12f, -.75f, .18f, -.08f, -.06f, .52f, .03f, -.16f, 0}},
    {{.38f, .04f, .87f, .05f, .10f, 0, .10f, .20f, .18f, 0, .10f, 0, -.18f, 0, .13f, -.2f, .24f, -.06f, -.05f, .17f, -.09f, -.07f, -.02f}}};
static const PoseKey CK_HOOK[] = {
    {{0, .04f, .87f, .05f, .10f, 0, .10f, .20f, .18f, 0, .10f, 0, -.18f, 0, .13f, -.2f, .24f, -.06f, -.05f, .17f, -.09f, -.07f, -.02f}},
    {{.10f, .04f, .80f, .10f, .20f, .10f, -.30f, -.45f, .20f, 0, .11f, 0, -.18f, 0, .13f, -.3f, .20f, -.05f, -.03f, .02f, -.22f, .16f, -.05f}},
    {{.20f, .16f, .90f, .02f, .02f, -.05f, .60f, .85f, .26f, 0, .10f, 0, -.10f, 0, .11f, -.85f, .12f, -.15f, .02f, .40f, .14f, -.20f, .10f}},
    {{.28f, .16f, .90f, .02f, .02f, -.05f, .60f, .90f, .26f, 0, .10f, 0, -.10f, 0, .11f, -.85f, .12f, -.15f, .02f, .34f, .24f, -.24f, .10f}},
    {{.55f, .06f, .88f, .03f, .08f, 0, .10f, .15f, .14f, 0, .10f, 0, -.12f, 0, .12f, -.1f, .18f, -.16f, -.02f, .14f, -.18f, -.03f, -.02f}}};
static const PoseKey CK_KICK[] = {
    {{0, 0, .88f, .03f, .08f, 0, 0, 0, .10f, 0, .09f, 0, -.16f, 0, .12f, -.3f, .20f, -.12f, 0, .16f, -.14f, 0, -.02f}},
    {{.13f, .05f, .88f, -.08f, .18f, -.05f, .30f, -.10f, .06f, 0, .06f, 0, .26f, .42f, .08f, -.35f, .24f, -.05f, .06f, .06f, -.18f, .14f, 0}},
    {{.21f, .14f, .91f, -.46f, .14f, -.12f, .70f, -.35f, .04f, 0, .05f, 0, .93f, 1.00f, .02f, .75f, .28f, -.02f, .14f, -.05f, -.25f, .22f, .02f}},
    {{.27f, .14f, .91f, -.42f, .14f, -.12f, .65f, -.30f, .04f, 0, .05f, 0, .90f, .95f, .02f, .70f, .28f, -.02f, .14f, -.05f, -.25f, .22f, .02f}},
    {{.40f, .04f, .88f, -.02f, .12f, 0, .15f, 0, .04f, 0, .08f, 0, .26f, .22f, .10f, 0, .18f, -.20f, .06f, .10f, -.28f, .08f, -.02f}},
    {{.56f, 0, .90f, .01f, .06f, 0, 0, 0, .05f, 0, .10f, 0, .05f, 0, .11f, 0, .10f, -.40f, .06f, .10f, -.40f, .06f, -.03f}}};
static const PoseKey CK_BAT[] = {
    {{0, 0, .87f, .04f, .08f, 0, .05f, -.35f, .16f, 0, .12f, 0, -.16f, 0, .14f, -.1f, .30f, -.05f, -.24f, .10f, .04f, .02f, -.02f}},
    {{.14f, -.04f, .85f, 0, .06f, .05f, -.35f, -1.0f, .20f, 0, .13f, 0, -.18f, 0, .15f, -.1f, .26f, .06f, -.34f, .0f, .12f, .12f, -.02f}},
    {{.25f, .12f, .86f, .10f, .16f, 0, .45f, .55f, .30f, 0, .13f, 0, -.16f, 0, .14f, -.75f, .42f, -.10f, .02f, .50f, -.08f, -.22f, -.05f}},
    {{.33f, .12f, .86f, .10f, .18f, -.05f, .60f, 1.05f, .30f, 0, .13f, 0, -.16f, 0, .14f, -.85f, .20f, -.06f, .24f, .34f, .0f, -.40f, -.05f}},
    {{.62f, .02f, .89f, .03f, .07f, 0, .05f, .0f, .12f, 0, .11f, 0, -.10f, 0, .12f, 0, .14f, -.34f, .03f, .12f, -.40f, .06f, -.03f}}};
static const PoseKey CK_LAND[] = {
    {{0, 0, .80f, .10f, .28f, 0, 0, 0, .10f, 0, .13f, 0, -.06f, 0, .13f, -.1f, .22f, -.12f, .24f, .22f, -.12f, .24f, -.20f}},
    {{.09f, -.02f, .58f, .22f, .55f, 0, 0, .05f, .10f, 0, .14f, 0, -.08f, 0, .14f, -.35f, .24f, -.34f, .22f, .26f, -.36f, .20f, -.30f}},
    {{.40f, 0, .90f, .02f, .08f, 0, 0, 0, .05f, 0, .11f, 0, -.04f, 0, .11f, 0, .10f, -.47f, .08f, .10f, -.47f, .08f, -.05f}}};
static const PoseKey CK_ROLL[] = {
    {{0, 0, .70f, .35f, .55f, 0, 0, 0, .10f, 0, .12f, 0, -.10f, 0, .12f, -.3f, .38f, -.10f, .02f, .38f, -.10f, .02f, -.5f}},
    {{.14f, .10f, .42f, 1.35f, .95f, .10f, 0, .2f, -.22f, .02f, .11f, -.9f, -.30f, .06f, .12f, -1.1f, .34f, .16f, .04f, .30f, .10f, .0f, -1.0f}},
    {{.29f, .18f, .31f, 2.95f, .95f, .10f, 0, .2f, -.02f, .68f, .10f, -2.3f, .06f, .72f, .12f, -2.5f, .28f, -.15f, -.02f, .26f, -.16f, -.02f, -2.4f}},
    {{.43f, .10f, .17f, 4.45f, .80f, 0, 0, 0, .42f, .46f, .10f, -4.6f, .36f, .40f, .12f, -4.8f, .30f, -.22f, 0, .28f, -.22f, 0, -4.4f}},
    {{.56f, -.02f, .36f, 5.60f, .70f, 0, 0, 0, .20f, .02f, .11f, -6.1f, .08f, 0, .12f, -6.28f, .30f, -.18f, .06f, .28f, -.2f, .05f, -5.9f}},
    {{.80f, 0, .90f, 6.283f, .10f, 0, 0, 0, .05f, 0, .11f, -6.283f, -.04f, 0, .11f, -6.283f, .10f, -.45f, .08f, .10f, -.45f, .08f, -6.33f}}};
static const PoseKey CK_UPBACK[] = {
    {{0, -.42f, .13f, -1.50f, .02f, 0, 0, 0, .40f, .05f, .12f, 1.30f, .38f, .06f, .14f, 1.25f, .05f, -.42f, .20f, .05f, -.42f, .20f, 1.3f}},
    {{.32f, -.40f, .13f, -1.05f, .30f, 0, 0, .15f, .26f, .0f, .13f, .45f, .36f, .02f, .15f, .8f, -.12f, -.36f, .24f, .10f, -.36f, .20f, .7f}},
    {{.60f, -.34f, .17f, -.38f, .45f, -.12f, 0, -.25f, .04f, 0, .14f, .05f, .20f, 0, .16f, .15f, -.16f, -.42f, .22f, .30f, -.26f, .10f, .2f}},
    {{.88f, -.15f, .42f, .25f, .50f, -.08f, 0, -.15f, .04f, 0, .13f, 0, -.06f, 0, .14f, -.45f, -.02f, -.48f, .18f, .30f, -.34f, .06f, 0}},
    {{1.12f, -.02f, .74f, .18f, .28f, 0, 0, 0, .05f, 0, .11f, 0, -.05f, 0, .12f, -.1f, .16f, -.44f, .10f, .20f, -.42f, .08f, -.05f}},
    {{1.36f, 0, .950f, 0, .05f, 0, 0, 0, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .06f, -.50f, .06f, .06f, -.50f, .06f, -.05f}}};
static const PoseKey CK_UPFRONT[] = {
    {{0, .02f, .12f, 1.50f, -.02f, 0, 0, 0, -.82f, .09f, .10f, -2.5f, -.80f, .09f, .13f, -2.5f, .16f, .14f, .14f, .16f, .14f, .14f, -.2f}},
    {{.30f, -.02f, .20f, 1.28f, -.22f, 0, 0, 0, -.72f, .03f, .10f, -1.7f, -.62f, .02f, .15f, -1.6f, .34f, .02f, .10f, .34f, .02f, .10f, .1f}},
    {{.58f, -.12f, .42f, .95f, -.02f, 0, 0, .10f, -.48f, 0, .11f, -1.2f, .02f, .06f, .15f, -.2f, .42f, -.22f, .06f, .40f, -.26f, .08f, .1f}},
    {{.84f, -.04f, .56f, .45f, .28f, 0, 0, .10f, -.34f, 0, .11f, -.95f, .16f, 0, .13f, 0, .30f, -.38f, .08f, .26f, -.36f, .04f, 0}},
    {{1.10f, .02f, .80f, .15f, .18f, 0, 0, 0, -.14f, 0, .11f, -.4f, .08f, 0, .12f, 0, .14f, -.46f, .08f, .16f, -.44f, .06f, -.05f}},
    {{1.36f, 0, .950f, 0, .05f, 0, 0, 0, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .06f, -.50f, .06f, .06f, -.50f, .06f, -.05f}}};
// Climbing: the root is carried up the wall by the caller; 0..1 is progress, hands are pinned to the edge until about .8.
static const PoseKey CK_CLIMB[] = {
    {{0, -.02f, .90f, .02f, .02f, 0, 0, 0, .10f, 0, .10f, 0, -.05f, 0, .11f, -.4f, .22f, .44f, .02f, .22f, .44f, .02f, .5f}},
    {{.22f, -.10f, .96f, -.05f, -.02f, 0, 0, .1f, .20f, .20f, .10f, .55f, -.02f, .02f, .11f, -.8f, .20f, .50f, .04f, .20f, .50f, .04f, .6f}},
    {{.48f, -.06f, .94f, .10f, .05f, .03f, .1f, -.1f, .06f, .12f, .10f, -.5f, .24f, .46f, .10f, .35f, .30f, .10f, .08f, .30f, .10f, .08f, .3f}},
    {{.70f, .04f, .86f, .50f, .28f, 0, 0, 0, .02f, .24f, .10f, -.9f, .28f, .42f, .14f, .1f, .28f, -.30f, .10f, .28f, -.30f, .10f, -.2f}},
    {{.86f, .02f, .60f, .42f, .40f, 0, 0, .1f, -.22f, .10f, .11f, -.9f, .14f, .02f, .13f, 0, .26f, -.40f, .10f, .26f, -.40f, .10f, -.1f}},
    {{1, 0, .90f, .03f, .08f, 0, 0, 0, -.05f, 0, .10f, -.1f, .06f, 0, .11f, 0, .10f, -.47f, .07f, .10f, -.47f, .07f, -.05f}}};
// Over a low wall or a fence: the left hand takes the weight while the legs swing across.
static const PoseKey CK_VAULT[] = {
    {{0, 0, .86f, .14f, .14f, 0, .1f, -.2f, .20f, .05f, .09f, -.1f, -.30f, .05f, .10f, -.9f, .36f, -.20f, .06f, .05f, -.36f, .16f, -.15f}},
    {{.30f, .02f, .98f, .28f, .22f, -.20f, .3f, -.3f, .0f, .38f, .02f, -.9f, .12f, .60f, .26f, -.5f, .16f, -.44f, .06f, .10f, -.12f, .34f, -.15f}},
    {{.62f, .04f, 1.02f, .10f, .28f, -.22f, .35f, -.4f, .34f, .60f, .02f, -.1f, .42f, .66f, .26f, .1f, -.16f, -.44f, .10f, .24f, .0f, .34f, -.15f}},
    {{1, 0, .82f, .10f, .22f, 0, 0, 0, .20f, 0, .11f, .1f, -.08f, .06f, .12f, -.3f, .12f, -.26f, .24f, .22f, -.16f, .24f, -.2f}}};
static const PoseKey CK_COWER[] = {
    {{0, -.02f, .60f, .16f, .62f, 0, 0, .05f, .10f, 0, .12f, 0, -.14f, 0, .12f, -.45f, .16f, .24f, -.06f, .14f, .28f, -.06f, -.7f}},
    {{1, -.06f, .36f, .22f, .86f, 0, 0, 0, .08f, 0, .12f, 0, -.16f, 0, .13f, -.8f, .06f, .20f, -.11f, .04f, .22f, -.11f, -1.0f}}};
static const PoseKey CK_HANDSUP[] = {{{0, 0, .947f, 0, .03f, 0, 0, 0, .03f, 0, .12f, 0, -.02f, 0, .12f, 0, .10f, .40f, .14f, .10f, .40f, .14f, 0}},
                                     {{1, 0, .932f, .02f, .02f, 0, 0, .04f, .03f, 0, .12f, 0, -.02f, 0, .12f, 0, .07f, .43f, .10f, .07f, .43f, .10f, -.05f}}};
static const PoseKey CK_FALLEN[] = {
    {{0, 0, .12f, -1.48f, .03f, 0, 0, .1f, .62f, .16f, .14f, .4f, .82f, .05f, .16f, 1.2f, .10f, -.38f, .24f, .20f, -.20f, .30f, 1.2f}},
    {{1, 0, .12f, -1.30f, .12f, .05f, 0, -.1f, .60f, .18f, .12f, .4f, .78f, .06f, .18f, 1.2f, .12f, -.30f, .20f, .24f, -.12f, .18f, 1.0f}}};
// What he does while nobody touches the controls.
static const PoseKey CK_STRETCH[] = {
    {{0, 0, .950f, 0, .05f, 0, 0, 0, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .06f, -.50f, .06f, .06f, -.50f, .06f, -.05f}},
    {{.8f, 0, .954f, -.04f, -.02f, 0, 0, 0, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .12f, .30f, .10f, .12f, .30f, .10f, .15f}},
    {{1.5f, 0, .967f, -.07f, -.08f, .06f, 0, 0, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .02f, .52f, -.06f, .02f, .52f, -.06f, .45f}},
    {{2.2f, 0, .962f, -.06f, -.08f, -.07f, 0, 0, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .0f, .52f, -.06f, .02f, .52f, -.06f, .40f}},
    {{3.2f, 0, .950f, 0, .05f, 0, 0, 0, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .06f, -.50f, .06f, .06f, -.50f, .06f, -.05f}}};
static const PoseKey CK_WATCH[] = {
    {{0, 0, .950f, 0, .05f, 0, 0, 0, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .06f, -.50f, .06f, .06f, -.50f, .06f, -.05f}},
    {{.5f, 0, .947f, 0, .10f, .02f, 0, .05f, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .28f, -.16f, -.14f, .06f, -.50f, .06f, -.40f}},
    {{1.6f, 0, .947f, 0, .10f, .02f, 0, .05f, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .28f, -.15f, -.14f, .06f, -.50f, .06f, -.42f}},
    {{2.2f, 0, .950f, 0, .05f, 0, 0, 0, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .06f, -.50f, .06f, .06f, -.50f, .06f, -.05f}}};
static const PoseKey CK_SHAKE[] = {
    {{0, 0, .950f, 0, .05f, 0, 0, 0, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .06f, -.50f, .06f, .06f, -.50f, .06f, -.05f}},
    {{.5f, 0, .932f, 0, .08f, -.08f, .1f, -.1f, .04f, 0, .08f, 0, .16f, .14f, .12f, .3f, .08f, -.46f, .12f, .10f, -.44f, .10f, -.35f}},
    {{.8f, 0, .932f, 0, .08f, -.08f, -.1f, .1f, .04f, 0, .08f, 0, .02f, .12f, .16f, -.5f, .08f, -.46f, .12f, .10f, -.44f, .10f, -.35f}},
    {{1.1f, 0, .932f, 0, .08f, -.08f, .1f, -.1f, .04f, 0, .08f, 0, .16f, .14f, .12f, .3f, .08f, -.46f, .12f, .10f, -.44f, .10f, -.30f}},
    {{1.7f, 0, .950f, 0, .05f, 0, 0, 0, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .06f, -.50f, .06f, .06f, -.50f, .06f, -.05f}}};
#define CLIP(a) \
  Clip { a, (int)(sizeof(a) / sizeof(a[0])) }
extern const Clip CL_JAB = CLIP(CK_JAB), CL_CROSS = CLIP(CK_CROSS), CL_HOOK = CLIP(CK_HOOK), CL_KICK = CLIP(CK_KICK), CL_BAT = CLIP(CK_BAT),
                  CL_LAND = CLIP(CK_LAND), CL_ROLL = CLIP(CK_ROLL), CL_UPBACK = CLIP(CK_UPBACK), CL_UPFRONT = CLIP(CK_UPFRONT), CL_CLIMB = CLIP(CK_CLIMB),
                  CL_VAULT = CLIP(CK_VAULT), CL_COWER = CLIP(CK_COWER), CL_HANDSUP = CLIP(CK_HANDSUP), CL_FALLEN = CLIP(CK_FALLEN),
                  CL_STRETCH = CLIP(CK_STRETCH), CL_WATCH = CLIP(CK_WATCH), CL_SHAKE = CLIP(CK_SHAKE);
#undef CLIP
PoseKey keyAt(const Clip &c, float t) {  // smooth through the keys, flat at both ends
  if (t <= c.k[0].v[0]) return c.k[0];
  if (t >= c.len()) return c.k[c.n - 1];
  int i = 1;
  while (c.k[i].v[0] < t) i++;
  const float *a = c.k[i - 1].v, *b = c.k[i].v;
  float h = b[0] - a[0], u = (t - a[0]) / h, u2 = u * u, u3 = u2 * u;
  PoseKey o;
  o.v[0] = t;
  for (int k = 1; k < KP_N; k++) {
    float ma = i > 1 ? (b[k] - c.k[i - 2].v[k]) / (b[0] - c.k[i - 2].v[0]) : 0, mb = i + 1 < c.n ? (c.k[i + 1].v[k] - a[k]) / (c.k[i + 1].v[0] - a[0]) : 0;
    if (i > 1 && (a[k] - c.k[i - 2].v[k]) * (b[k] - a[k]) <= 0) ma = 0;
    if (i + 1 < c.n && (b[k] - a[k]) * (c.k[i + 1].v[k] - b[k]) <= 0) mb = 0;
    o.v[k] = a[k] * (2 * u3 - 3 * u2 + 1) + ma * h * (u3 - 2 * u2 + u) + b[k] * (3 * u2 - 2 * u3) + mb * h * (u3 - u2);
  }
  return o;
}
PoseKey mixKey(const PoseKey &a, const PoseKey &b, float t) {
  PoseKey o;
  for (int i = 0; i < KP_N; i++) o.v[i] = lerp(a.v[i], b.v[i], t);
  return o;
}
BodyIn poseBody(vec3 p, float yaw, const PoseKey &key, const Look &L, float grip) {
  const float *k = key.v;
  BodyIn b;
  const vec3 F = yawDir(yaw), U{0, 1, 0}, R_ = cross(F, U);
  b.shW = L.fem ? .158f : .185f;
  auto turn = [&](float a) { return U * cosf(a) + F * sinf(a); };
  auto front = [&](float a) { return F * cosf(a) - U * sinf(a); };
  float tl = k[KP_TILT], tb = tl + k[KP_BEND];
  vec3 ff = front(tl), sf = front(tb);
  b.up = norm(turn(tl) + R_ * k[KP_SIDE]);
  b.spine = norm(turn(tb) + R_ * (k[KP_SIDE] * 1.4f));
  b.hipR = norm(projPlane(R_ * cosf(k[KP_HTW]) + ff * sinf(k[KP_HTW]), b.up));
  b.shR = norm(projPlane(R_ * cosf(k[KP_STW]) + sf * sinf(k[KP_STW]), b.spine));
  sf = norm(projPlane(sf, b.spine));
  b.pelvis = p + F * k[KP_X] + U * k[KP_Y];
  b.look = F * cosf(k[KP_LOOK]) + U * sinf(k[KP_LOOK]);
  for (int q = 0; q < 2; q++) {
    const float o = q ? 1.f : -1.f, *f = k + (q ? KP_RX : KP_LX), *h = k + (q ? KP_BX : KP_AX), pt = f[3], pv = sinf(pt) < 0 ? .13f : -.06f;
    vec3 d0 = norm(F + R_ * (o * .14f)), d = d0 * cosf(pt) + U * sinf(pt), up = U * cosf(pt) - d0 * sinf(pt),
         at = p + F * f[0] + d0 * pv + U * f[1] + R_ * (o * f[2]), an = at - d * pv + up * ANKLE;
    (q ? b.anR : b.anL) = an;
    (q ? b.toeR : b.toeL) = an + d * .15f;
    (q ? b.upR : b.upL) = up;
    (q ? b.kneeR : b.kneeL) = ff + R_ * (o * .14f);
    vec3 sh = shoulderAt(b, q);
    (q ? b.haR : b.haL) = sh + sf * h[0] + b.spine * h[1] + b.shR * (o * h[2]);
    (q ? b.elbR : b.elbL) = -sf * .75f - b.spine * .55f + b.shR * (o * .55f);
    if (grip > 0) (q ? b.pmR : b.pmL) = restPalm(norm((q ? b.haR : b.haL) - sh + sf * .1f), sf, b.spine, q) * lerp(.07f, .112f, grip);
  }
  return b;
}
Skel clipSkel(vec3 p, float yaw, const Clip &c, float t, const Look &L, float grip) {
  return sized(solveBody(poseBody(p, yaw, keyAt(c, t), L, grip)), p, L.scale);
}
// Puts a hand somewhere definite. w 0..1 how much; pole: where the elbow points; palm: the way the palm faces (its length sets the grip, .11 is a fist).
void reachTo(BodyIn &b, int q, vec3 target, vec3 pole, float w, vec3 palm) {
  vec3 &h = q ? b.haR : b.haL, &e = q ? b.elbR : b.elbL;
  h = lerp(h, target, w);
  e = lerp(norm(e), norm(pole), w);
  if (len(palm) > .01f && w > .5f) (q ? b.pmR : b.pmL) = palm;
}
// Turns a closed hand so that what it holds sticks out of the thumb side along t.
void gripAlong(BodyIn &b, int q, vec3 t) {
  vec3 fd = norm((q ? b.haR : b.haL) - shoulderAt(b, q));
  vec3 pm = norm(cross(t, fd));
  (q ? b.pmR : b.pmL) = pm * (q ? .112f : -.112f);
}
// Both hands on a gun pointed along d. kick 0..1 is the recoil; small guns are held at arm's length, long ones close.
void aimPose(BodyIn &b, vec3 d, bool smg, float w, float kick, bool rifle) {
  vec3 up = norm(projPlane({0, 1, 0}, d)), r = cross(d, up), ch = b.pelvis + b.spine * .36f;
  b.look = norm(lerp(b.look, d, w));
  vec3 f0 = norm(flat(d)), sr = cross(f0, vec3{0, 1, 0});
  b.shR = norm(lerp(b.shR, projPlane(sr + f0 * (smg ? -.30f : .10f), b.spine), w));
  b.hipR = norm(lerp(b.hipR, projPlane(sr - f0 * .12f, b.up), w * .6f));
  vec3 g = ch + vec3{0, smg ? .06f : .15f, 0} + d * (smg ? .30f : .48f) + r * (smg ? .12f : .05f) - d * (.07f * kick) + up * (.05f * kick);
  if (rifle) g += up * .045f - d * .06f;  // the butt at the shoulder and the eye behind the scope
  reachTo(b, 1, g, -up * .9f + r * .5f, w, -r * .112f);
  reachTo(b, 0, rifle ? g + d * .30f - r * .01f + up * .05f : smg ? g + d * .13f - r * .03f + up * .012f : g - r * .055f - up * .035f - d * .01f, -up * .8f - r * .6f, w,
          smg ? up * .1f + r * .05f : r * .112f);
}

// The hands go round on a circle about the chest and the club hinges at the wrists, both in the slanting plane through the ball.
BodyIn golfBody(vec3 p, float yaw, ClubKind club, float s, float size, const Look &L, vec3 &shaft) {
  const vec3 F = yawDir(yaw), U{0, 1, 0}, R_ = cross(F, U);
  const bool putt = club == CLUB_PUTTER;
  const float A = putt ? .62f : club == CLUB_WOOD ? 2.35f : 2.15f, H = putt ? 0 : club == CLUB_WOOD ? 1.65f : 1.50f;
  float a, hinge;  // of the arms and of the wrists, above 0 away from the target
  if (s < 1) {
    a = smooth(0, 1, s), hinge = smooth(.15f, .9f, s);
  } else if (s < 2) {  // the wrists let go late
    const float u = s - 1;
    a = 1 - u * u * (1.6f - .6f * u), hinge = 1 - smooth(.35f, 1, u);
  } else {
    const float u = sat(s - 2), e = u * (2 - u);
    a = -e * (putt ? .9f : 1.08f), hinge = -smooth(.25f, .85f, u);
  }
  const float turn = a * size, on = putt ? 0 : smooth(1.1f, 2.4f, s) * size;  // on: his weight goes over to the left foot
  PoseKey k = {};
  float *q = k.v;
  const float wide = putt ? .15f : club == CLUB_WOOD ? .25f : .20f;
  q[KP_X] = lerp(-.13f, -.03f, smooth(2.2f, 3, s) * size);
  q[KP_Y] = putt ? .90f : .875f + .035f * on;
  q[KP_TILT] = .10f;
  q[KP_BEND] = lerp(putt ? .58f : .46f, .10f, smooth(2.1f, 3, s) * size);
  q[KP_SIDE] = putt ? 0 : .05f - .06f * on;
  q[KP_HTW] = putt ? 0 : turn > 0 ? -.62f * turn + .45f * smooth(1.2f, 2, s) * size : .45f * size - 1.05f * turn;
  q[KP_STW] = putt ? -.20f * turn : -1.30f * turn;
  q[KP_LZ] = wide, q[KP_RZ] = wide;
  q[KP_RP] = -.95f * smooth(2.1f, 3, s) * (putt ? 0 : size);  // up on the right toe at the end
  q[KP_RY] = .07f * smooth(2.1f, 3, s) * (putt ? 0 : size);
  q[KP_RX] = .05f * smooth(2.1f, 3, s) * (putt ? 0 : size);
  BodyIn b = poseBody(p, yaw, k, L);
  b.pelvis -= R_ * (.14f * on);
  const vec3 S = (shoulderAt(b, 0) + shoulderAt(b, 1)) * .5f, ball = p + F * CLUB_BALL[club] + U * .03f - R_ * (putt ? .02f : .06f);
  PoseKey k0 = k;  // where the chest was before he moved: the circle does not wander with him
  k0.v[KP_X] = -.13f, k0.v[KP_BEND] = putt ? .58f : .46f, k0.v[KP_STW] = 0, k0.v[KP_Y] = putt ? .90f : .875f, k0.v[KP_SIDE] = .05f * !putt;
  const BodyIn b0 = poseBody(p, yaw, k0, L);
  const vec3 S0 = (shoulderAt(b0, 0) + shoulderAt(b0, 1)) * .5f, H0 = S0 + F * (putt ? .10f : .15f) - U * (putt ? .50f : .51f);
  const vec3 d0 = norm(H0 - S0), c0 = norm(ball - H0);
  const float an = turn * A, cl = an + hinge * H * (s < 1 || size > .5f ? size : size * .6f), reach = len(H0 - S0) - .09f * sat(fabsf(an) / 2.2f);
  const vec3 arm = d0 * cosf(an) + R_ * sinf(an), hand = S + arm * reach;
  shaft = norm(c0 * cosf(cl) + R_ * sinf(cl));
  for (int i = 0; i < 2; i++) {  // the left hand is at the end of the grip, the right one below it
    const vec3 g = hand + shaft * (i ? .085f : 0), sh = shoulderAt(b, i), fd = norm(g - sh);
    reachTo(b, i, g - fd * .07f, -U * .8f + R_ * (i ? .5f : -.5f) - F * .25f, 1);
    gripAlong(b, i, shaft);
  }
  const vec3 head = b.pelvis + b.spine * .72f;
  b.look = norm(lerp(norm(ball - head), norm(-R_ + U * .12f), smooth(putt ? 2.3f : 2.15f, 2.9f, s)));
  return b;
}

// ---- working with finished skeletons ---------------------------------------------
Skel blendSkel(const Skel &a, const Skel &b, float t) {
  if (t <= 0) return a;
  if (t >= 1) return b;
  Skel o;
  o.j[0] = lerp(a.j[0], b.j[0], t);
  for (int i = 1; i < J_N; i++) {
    int p = PARENT[i];
    vec3 u = a.j[i] - a.j[p], v = b.j[i] - b.j[p];
    float lu = len(u), lv = len(v);
    vec3 d = u * ((1 - t) / std::max(lu, 1e-5f)) + v * (t / std::max(lv, 1e-5f));
    if (dot(d, d) < 1e-4f) d = cross(u, vec3{.3f, .9f, .2f});
    o.j[i] = o.j[p] + norm(d) * lerp(lu, lv, t);
  }
  return o;
}
Skel moved(Skel k, vec3 from, float y0, vec3 to, float y1) {
  quat q = qaxis({0, 1, 0}, y0 - y1);
  for (auto &p : k.j) p = to + qrot(q, p - from);
  return k;
}  // carries a pose along with a body that has moved and turned
