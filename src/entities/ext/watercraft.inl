// Procedural 3D mesh builder for player-usable small watercraft (VC_BOAT).
// Local axes: x = 0 center (-L/2 stern .. +L/2 bow), y = 0 waterline, +z starboard.
// kind: 0 jetski, 1 runabout, 2 skiff, 3 sailboat, 4 rowboat.

static inline float wcHullW(float t, float B, float full, float stern) {
  float q = t < full ? 0.f : (t - full) / (1.f - full);
  return B * .5f * powf(std::max(0.f, 1.f - q * q), .72f) * lerp(stern, 1.f, smooth(0.f, .16f, t));
}

template <class F>
static inline void wcPatch(MB& m, int nu, int nv, F fn) {
  for (int i = 0; i < nu; i++)
    for (int j = 0; j < nv; j++) {
      float u0 = (float)i / nu, u1 = (i + 1.f) / nu, v0 = (float)j / nv, v1 = (j + 1.f) / nv;
      m.quad(fn(u0, v0), fn(u1, v0), fn(u1, v1), fn(u0, v1));
    }
}

static inline void wcSmallHull(MB& m, float L, float B, float gunY, float soleY, float draft, float rake, float sheer, float full, float stern,
                               float deckStart, float aftDeck, float coamW, unsigned hullC, unsigned stripeC, unsigned bootC, unsigned deckC,
                               unsigned soleC, int segs) {
  const float x0 = -L * .5f;
  auto P = [&](float t, float v, float s) {
    float f = full - .08f * (1.f - v), q = t < f ? 0.f : (t - f) / (1.f - f);
    float w = B * .5f * powf(std::max(0.f, 1.f - q * q), lerp(1.12f, .72f, v)) * lerp(stern, 1.f, smooth(0.f, .16f, t)) *
              lerp(.68f, 1.f, smooth(0.f, .45f, v));
    return vec3{x0 + t * (L - rake * (1.f - v)), lerp(-draft, gunY + sheer * t * t, v), s * std::max(w, .03f)};
  };
  const float hTot = gunY + draft;
  const float vBoot = clampf((draft + .12f) / std::max(.1f, hTot), .15f, .55f);
  const float vStr0 = clampf(vBoot + .20f * (1.f - vBoot), vBoot + .04f, .72f);
  const float vStr1 = clampf(vStr0 + .12f * (1.f - vBoot), vStr0 + .04f, .82f);
  for (float s : {-1.f, 1.f}) {
    const float va[4] = {0.f, vBoot, vStr0, vStr1}, vb[4] = {vBoot, vStr0, vStr1, 1.f};
    const Finish ff[4] = {S(bootC, M_METAL, .58f), S(hullC, M_CARPAINT, .30f), S(stripeC, M_CARPAINT, .28f), S(hullC, M_CARPAINT, .30f)};
    for (int k = 0; k < 4; k++) {
      m.st = ff[k];
      wcPatch(m, segs, 1, [&](float u, float v) { return P(s > 0 ? u : 1.f - u, lerp(va[k], vb[k], v), s); });
    }
  }
  // Keel bottom closure so underwater hull looks solid from any angle
  m.st = S(bootC, M_METAL, .60f);
  for (int i = 0; i < segs; i++) {
    float a = (float)i / segs, b = (i + 1.f) / segs;
    m.quad(P(a, 0, -1), P(b, 0, -1), P(b, 0, 1), P(a, 0, 1));
  }
  // Stern transom
  m.st = S(hullC, M_CARPAINT, .32f);
  for (int k = 0; k < 3; k++) m.quad(P(0, k / 3.f, -1), P(0, k / 3.f, 1), P(0, (k + 1) / 3.f, 1), P(0, (k + 1) / 3.f, -1));
  // Rubber rub-rail
  m.st = S(0x1b1d20, M_RUBBER, .86f);
  for (int i = 0; i < segs; i++) {
    float a = (float)i / segs, b = (i + 1.f) / segs;
    for (float s : {-1.f, 1.f}) {
      vec3 p0 = P(a, 1.f, s), p1 = P(b, 1.f, s);
      m.cyl(p0 + vec3{0, -.02f, s * .018f}, p1 + vec3{0, -.02f, s * .018f}, .032f, .032f, 5, false);
    }
  }
  // Foredeck
  m.st = S(deckC, M_CARPAINT, .38f);
  for (int i = 0; i < 5; i++) {
    float a = lerp(deckStart, 1.f, i / 5.f), b = lerp(deckStart, 1.f, (i + 1.f) / 5.f);
    float wa = wcHullW(a, B, full, stern), wb = wcHullW(b, B, full, stern);
    m.quad({x0 + a * L, gunY + sheer * a * a, wa}, {x0 + b * L, gunY + sheer * b * b, wb}, {x0 + b * L, gunY + sheer * b * b, -wb},
           {x0 + a * L, gunY + sheer * a * a, -wa});
  }
  // Aft transom deck
  if (aftDeck > .01f) {
    float w0 = wcHullW(0.f, B, full, stern), w1 = wcHullW(aftDeck, B, full, stern);
    m.quad({x0, gunY, w0}, {x0 + aftDeck * L, gunY + sheer * aftDeck * aftDeck, w1}, {x0 + aftDeck * L, gunY + sheer * aftDeck * aftDeck, -w1},
           {x0, gunY, -w0});
  }
  // Gunwales & recessed cockpit liner
  int cSegs = std::max(3, segs / 2);
  for (int i = 0; i < cSegs; i++) {
    float a = lerp(aftDeck, deckStart, (float)i / cSegs), b = lerp(aftDeck, deckStart, (i + 1.f) / cSegs);
    float ya = gunY + sheer * a * a, yb = gunY + sheer * b * b;
    float wa = wcHullW(a, B, full, stern), wb = wcHullW(b, B, full, stern);
    float ia = std::max(.22f, wa - coamW), ib = std::max(.22f, wb - coamW);
    m.st = S(deckC, M_CARPAINT, .38f);
    m.quad({x0 + a * L, ya, wa}, {x0 + b * L, yb, wb}, {x0 + b * L, yb, ib}, {x0 + a * L, ya, ia});
    m.quad({x0 + a * L, ya, -ia}, {x0 + b * L, yb, -ib}, {x0 + b * L, yb, -wb}, {x0 + a * L, ya, -wa});
    m.st = S(0xe8e5dc, M_PLAIN, .55f);
    m.quad({x0 + b * L, soleY, ib}, {x0 + a * L, soleY, ia}, {x0 + a * L, ya, ia}, {x0 + b * L, yb, ib});
    m.quad({x0 + a * L, soleY, -ia}, {x0 + b * L, soleY, -ib}, {x0 + b * L, yb, -ib}, {x0 + a * L, ya, -ia});
    m.st = S(soleC, soleC == 0xb49668 ? M_WOOD : M_PLAIN, .78f);
    m.quad({x0 + a * L, soleY, ia}, {x0 + b * L, soleY, ib}, {x0 + b * L, soleY, -ib}, {x0 + a * L, soleY, -ia});
  }
  // Cockpit bulkheads
  float wf = std::max(.22f, wcHullW(deckStart, B, full, stern) - coamW);
  float wr = std::max(.22f, wcHullW(aftDeck, B, full, stern) - coamW);
  m.st = S(0xe8e5dc, M_PLAIN, .55f);
  m.quad({x0 + deckStart * L, soleY, -wf}, {x0 + deckStart * L, soleY, wf}, {x0 + deckStart * L, gunY + sheer * deckStart * deckStart, wf},
         {x0 + deckStart * L, gunY + sheer * deckStart * deckStart, -wf});
  m.quad({x0 + aftDeck * L, soleY, wr}, {x0 + aftDeck * L, soleY, -wr}, {x0 + aftDeck * L, gunY + sheer * aftDeck * aftDeck, -wr},
         {x0 + aftDeck * L, gunY + sheer * aftDeck * aftDeck, wr});
}

static inline void wcOutboard(MB& m, MB& prop, float xStern, float transomY, unsigned cowlC, unsigned bandC, float scale = 1.f) {
  m.st = S(0x2a2d32, M_METAL, .42f, 0, .7f);
  m.bbox({xStern - .14f * scale, transomY - .26f * scale, -.11f * scale}, {xStern + .06f * scale, transomY + .06f * scale, .11f * scale});
  m.st = S(0x23262b, M_METAL, .36f, 0, .65f);
  m.bbox({xStern - .30f * scale, -.28f * scale, -.065f * scale}, {xStern - .10f * scale, transomY + .10f * scale, .065f * scale});
  m.bbox({xStern - .42f * scale, -.14f * scale, -.13f * scale}, {xStern - .08f * scale, -.10f * scale, .13f * scale});
  m.cyl({xStern - .42f * scale, -.22f * scale, 0}, {xStern - .12f * scale, -.22f * scale, 0}, .055f * scale, .04f * scale, 7);
  m.st = S(cowlC, M_CARPAINT, .26f);
  m.roundBox({xStern - .22f * scale, transomY + .30f * scale, 0}, {.22f * scale, .21f * scale, .16f * scale}, .07f * scale);
  m.st = S(bandC, M_CARPAINT, .28f);
  m.bbox({xStern - .43f * scale, transomY + .25f * scale, -.165f * scale}, {xStern - .01f * scale, transomY + .33f * scale, .165f * scale});
  // Spinning propeller blades around local origin (mounted at {xStern - 0.44*scale, -0.22*scale, 0})
  prop.st = S(0xb8bec4, M_METAL, .24f, 0, .85f);
  prop.cyl({-.04f * scale, 0, 0}, {.04f * scale, 0, 0}, .038f * scale, .038f * scale, 7);
  for (int b = 0; b < 3; b++) {
    float a = b * TAU / 3.f;
    vec3 d{0, cosf(a) * .14f * scale, sinf(a) * .14f * scale};
    prop.cyl({0, 0, 0}, d, .026f * scale, .016f * scale, 4, false);
  }
}

static inline void wcSteeringHelm(MB& m, vec3 c, float r = .17f) {
  m.st = S(0x2a2d32, M_METAL, .35f, 0, .75f);
  m.cyl(c + vec3{.14f, -.04f, 0}, c, .036f, .028f, 6, false);
  m.st = S(0x181a1d, M_RUBBER, .82f);
  for (int i = 0; i < 6; i++) {
    float a0 = i * TAU / 6.f, a1 = (i + 1) * TAU / 6.f;
    m.cyl(c + vec3{-.03f, cosf(a0) * r, sinf(a0) * r}, c + vec3{-.03f, cosf(a1) * r, sinf(a1) * r}, .018f, .018f, 5, false);
  }
  m.st = S(0xc8ced4, M_METAL, .18f, 0, .9f);
  for (int i = 0; i < 3; i++) {
    float a = i * TAU / 3.f + .5f;
    m.cyl(c + vec3{-.02f, 0, 0}, c + vec3{-.03f, cosf(a) * r, sinf(a) * r}, .012f, .012f, 4, false);
  }
  m.st = S(0xbec4ca, M_METAL, .22f, 0, .85f);
  m.cyl(c + vec3{.04f, -.06f, .24f}, c + vec3{.09f, .08f, .24f}, .012f, .012f, 5, false);
  m.st = S(0xb82424, M_PLAIN, .4f);
  m.ball(c + vec3{.09f, .09f, .24f}, {.024f, .024f, .032f}, 5, 4);
}

static inline void wcLifeRing(MB& m, vec3 c, bool alongX, float r = .21f) {
  for (int i = 0; i < 8; i++) {
    float a0 = i * TAU / 8.f, a1 = (i + 1) * TAU / 8.f;
    m.st = S((i & 1) ? 0xe85a1c : 0xf4f2ea, M_PLAIN, .55f);
    vec3 o0 = alongX ? vec3{cosf(a0) * r, sinf(a0) * r, 0} : vec3{0, sinf(a0) * r, cosf(a0) * r};
    vec3 o1 = alongX ? vec3{cosf(a1) * r, sinf(a1) * r, 0} : vec3{0, sinf(a1) * r, cosf(a1) * r};
    m.cyl(c + o0, c + o1, .045f, .045f, 5, false);
  }
}

static inline void wcHardware(MB& m, float L, float B, float gunY, float sheer, float full, float stern, bool sternPole) {
  const float x0 = -L * .5f;
  m.st = S(0xd0d5da, M_METAL, .18f, 0, .92f);
  m.bbox({x0 + L * .86f - .09f, gunY + sheer * .74f, -.03f}, {x0 + L * .86f + .09f, gunY + sheer * .74f + .045f, .03f});
  for (float s : {-1.f, 1.f}) {
    float ws = wcHullW(.06f, B, full, stern) - .09f;
    m.bbox({x0 + L * .06f - .08f, gunY, s * ws - .025f}, {x0 + L * .06f + .08f, gunY + .04f, s * ws + .025f});
  }
  float wb = wcHullW(.80f, B, full, stern) - .06f;
  float yb = gunY + sheer * .64f + .03f;
  m.st = S(0xd82820, M_GLOW, .35f, .55f);
  m.ball({x0 + L * .80f, yb, -wb}, {.04f, .028f, .028f}, 5, 4);
  m.st = S(0x1ec854, M_GLOW, .35f, .55f);
  m.ball({x0 + L * .80f, yb, wb}, {.04f, .028f, .028f}, 5, 4);
  if (sternPole) {
    float ws = wcHullW(.04f, B, full, stern) - .10f;
    m.st = S(0xc8ced4, M_METAL, .22f, 0, .9f);
    m.cyl({x0 + L * .04f, gunY, ws}, {x0 + L * .04f, gunY + .72f, ws}, .012f, .010f, 5, false);
    m.st = S(0xfff4d8, M_GLOW, .3f, .60f);
    m.ball({x0 + L * .04f, gunY + .74f, ws}, {.032f, .038f, .032f}, 5, 4);
  }
}

template <class Builder>
void buildWatercraft(Builder& b, const VehSpec& s, int kind) {
  MB m(&b.o.body);
  MB prop(&b.o.part[VP_BUMP_F]);
  const bool hi = b.hi;
  const float L = s.half.x * 2.f, B = s.half.z * 2.f, x0 = -s.half.x;
  b.o.roofY = 4.2f;
  b.o.helmR = .17f;
  b.o.helmTilt = .35f;

  if (kind == 0) {
    // ---- 0. JET SKI / PERSONAL WATERCRAFT ----
    const float gunY = .40f;
    const unsigned topC = 0xf2f0ea, accC = 0x1b7a7e, botC = 0x1e2228;
    b.o.floorY = .42f;
    b.o.helm = {x0 + L * .52f, gunY + .48f, 0};
    b.o.helmR = .28f;
    b.o.helmTilt = .15f;

    auto JP = [&](float t, float v, float side) {
      float q = t < .48f ? 0.f : (t - .48f) / .52f;
      float w = B * .5f * powf(std::max(0.f, 1.f - q * q), lerp(1.15f, .68f, v)) * lerp(.82f, 1.f, smooth(0.f, .15f, t)) *
                lerp(.65f, 1.f, smooth(0.f, .5f, v));
      return vec3{x0 + t * (L - .28f * (1.f - v)), lerp(-.24f, gunY + .16f * t * t, v), side * std::max(w, .025f)};
    };
    const int segs = hi ? 8 : 5;
    for (float side : {-1.f, 1.f}) {
      m.st = S(botC, M_CARPAINT, .32f);
      wcPatch(m, segs, 1, [&](float u, float v) { return JP(side > 0 ? u : 1.f - u, lerp(0.f, .65f, v), side); });
      m.st = S(topC, M_CARPAINT, .26f);
      wcPatch(m, segs, 1, [&](float u, float v) { return JP(side > 0 ? u : 1.f - u, lerp(.65f, 1.f, v), side); });
    }
    m.st = S(botC, M_CARPAINT, .35f);
    for (int i = 0; i < segs; i++) {
      float a = (float)i / segs, bb = (i + 1.f) / segs;
      m.quad(JP(a, 0, -1), JP(bb, 0, -1), JP(bb, 0, 1), JP(a, 0, 1));
    }
    m.quad(JP(0, 0, -1), JP(0, 0, 1), JP(0, 1, 1), JP(0, 1, -1));
    m.st = S(0x1c1e22, M_METAL, .40f, 0, .7f);
    m.cyl({x0 - .10f, -.02f, 0}, {x0 + .05f, -.02f, 0}, .085f, .07f, 7);
    m.st = S(0x181a1d, M_RUBBER, .88f);
    for (int i = 0; i < segs; i++) {
      float a = (float)i / segs, bb = (i + 1.f) / segs;
      for (float side : {-1.f, 1.f})
        m.cyl(JP(a, 1, side) + vec3{0, 0, side * .02f}, JP(bb, 1, side) + vec3{0, 0, side * .02f}, .038f, .038f, 5, false);
    }
    m.st = S(topC, M_CARPAINT, .30f);
    for (int i = 0; i < 6; i++) {
      float a = i / 6.f, bb = (i + 1.f) / 6.f;
      vec3 pa = JP(a, 1, 1), pb = JP(bb, 1, 1);
      m.quad({pa.x, pa.y, pa.z}, {pb.x, pb.y, pb.z}, {pb.x, pb.y, -pb.z}, {pa.x, pa.y, -pa.z});
    }
    m.st = S(0x202226, M_RUBBER, .88f);
    for (float side : {-1.f, 1.f}) m.bbox({x0 + L * .10f, gunY + .01f, side * .24f - .12f}, {x0 + L * .56f, gunY + .03f, side * .24f + .12f});
    m.bbox({x0 + L * .02f, gunY + .01f, -.32f}, {x0 + L * .14f, gunY + .035f, .32f});
    // Sculpted cowl & hood
    m.st = S(accC, M_CARPAINT, .24f);
    m.roundBox({x0 + L * .64f, gunY + .16f, 0}, {L * .18f, .14f, B * .24f}, .09f);
    m.cyl({x0 + L * .72f, gunY + .16f, 0}, {x0 + L * .95f, gunY + .13f, 0}, B * .22f, .05f, 8);
    m.st = S(topC, M_CARPAINT, .24f);
    m.roundBox({x0 + L * .58f, gunY + .27f, 0}, {L * .13f, .13f, B * .19f}, .07f);
    // Wind deflector (opaque dark tinted metal-glass so always visible in opaque pass)
    m.st = S(0x162834, M_METAL, .12f, 0, .55f);
    m.quad({x0 + L * .68f, gunY + .36f, .18f}, {x0 + L * .56f, gunY + .50f, .15f}, {x0 + L * .56f, gunY + .50f, -.15f},
           {x0 + L * .68f, gunY + .36f, -.18f});
    m.quad({x0 + L * .68f, gunY + .36f, -.18f}, {x0 + L * .56f, gunY + .50f, -.15f}, {x0 + L * .56f, gunY + .50f, .15f},
           {x0 + L * .68f, gunY + .36f, .18f});
    m.st = S(accC, M_CARPAINT, .28f);
    for (float side : {-1.f, 1.f}) m.roundBox({x0 + L * .62f, gunY + .38f, side * .24f}, {.06f, .04f, .05f}, .02f);
    // Saddle & grab bar
    m.st = S(0x1c1e22, M_RUBBER, .82f);
    m.roundBox({x0 + L * .35f, gunY + .24f, 0}, {L * .20f, .12f, .19f}, .07f);
    m.st = S(accC, M_CLOTH, .75f);
    m.roundBox({x0 + L * .22f, gunY + .29f, 0}, {L * .09f, .09f, .17f}, .05f);
    m.st = S(0x222428, M_METAL, .4f, 0, .6f);
    m.cyl({x0 + L * .12f, gunY + .28f, -.14f}, {x0 + L * .12f, gunY + .28f, .14f}, .018f, .018f, 5, false);
    // Steering column + handlebars
    vec3 hb{x0 + L * .54f, gunY + .48f, 0};
    m.st = S(0x22252a, M_METAL, .35f, 0, .7f);
    m.cyl({x0 + L * .58f, gunY + .32f, 0}, hb, .035f, .028f, 6, false);
    m.roundBox(hb + vec3{.05f, -.01f, 0}, {.05f, .035f, .09f}, .02f);
    for (float side : {-1.f, 1.f}) {
      m.st = S(0xbec4ca, M_METAL, .22f, 0, .85f);
      m.cyl(hb, hb + vec3{-.06f, .02f, side * .25f}, .016f, .015f, 5, false);
      m.st = S(0x181a1d, M_RUBBER, .88f);
      m.cyl(hb + vec3{-.06f, .02f, side * .23f}, hb + vec3{-.09f, .02f, side * .34f}, .020f, .020f, 5, false);
    }
    return;
  }

  if (kind == 1) {
    // ---- 1. SPORT RUNABOUT / SPEEDBOAT ----
    const float gunY = .68f, soleY = .24f, sheer = .22f, full = .54f, stern = .82f;
    const unsigned hullC = 0xf2f0ea, stripeC = 0x1b3c6e, seatC = 0xe8e2d4;
    b.o.floorY = soleY;
    b.o.helm = {x0 + L * .51f, gunY - .02f, B * .21f};
    b.o.helmR = .16f;

    wcSmallHull(m, L, B, gunY, soleY, .44f, .45f, sheer, full, stern, .64f, .14f, .15f, hullC, stripeC, 0x2e1a1a, 0xf2f0ea, 0xb49668, hi ? 10 : 6);
    float wa = wcHullW(.07f, B, full, stern) - .18f;
    m.st = S(seatC, M_CLOTH, .72f);
    m.roundBox({x0 + L * .07f, gunY + .04f, 0}, {L * .06f, .05f, wa}, .03f);
    float wr = wcHullW(.22f, B, full, stern) - .18f;
    m.roundBox({x0 + L * .22f, soleY + .24f, 0}, {.22f, .08f, wr}, .04f);
    m.roundBox({x0 + L * .16f, soleY + .44f, 0}, {.07f, .16f, wr}, .04f);
    m.st = S(stripeC, M_CLOTH, .75f);
    m.bbox({x0 + L * .15f, soleY + .48f, -wr * .85f}, {x0 + L * .21f, soleY + .55f, wr * .85f});
    for (float side : {-1.f, 1.f}) {
      float cz = side * (B * .21f);
      m.st = S(0xb8bec4, M_METAL, .28f, 0, .85f);
      m.cyl({x0 + L * .42f, soleY, cz}, {x0 + L * .42f, soleY + .24f, cz}, .045f, .045f, 6, false);
      m.st = S(seatC, M_CLOTH, .70f);
      m.roundBox({x0 + L * .42f, soleY + .28f, cz}, {.22f, .07f, .24f}, .04f);
      m.roundBox({x0 + L * .34f, soleY + .50f, cz}, {.07f, .20f, .23f}, .04f);
      m.st = S(stripeC, M_CLOTH, .74f);
      m.roundBox({x0 + L * .35f, soleY + .58f, cz}, {.06f, .07f, .19f}, .03f);
    }
    float wd = wcHullW(.60f, B, full, stern) - .16f;
    m.st = S(0xe8e5dc, M_PLAIN, .48f);
    m.bbox({x0 + L * .56f, soleY + .34f, -wd}, {x0 + L * .64f, gunY + .06f, wd});
    m.st = S(0x1b1e24, M_PLAIN, .42f);
    m.bbox({x0 + L * .54f, gunY - .14f, .08f}, {x0 + L * .58f, gunY + .04f, wd - .05f});
    m.st = S(0xe8e4d4, M_GLOW, .3f, .22f);
    for (int g = 0; g < 3; g++) m.ball({x0 + L * .54f, gunY - .05f, .18f + g * .14f}, {.015f, .035f, .035f}, 5, 4);
    wcSteeringHelm(m, {x0 + L * .51f, gunY - .02f, B * .21f}, .16f);
    // Swept wrap-around windshield (dark glazed metal so visible from both sides)
    float wwF = wcHullW(.66f, B, full, stern) - .13f, wwR = wcHullW(.50f, B, full, stern) - .14f;
    float yW0 = gunY + sheer * .42f, yW1 = yW0 + .40f;
    m.st = S(0x1b3040, M_METAL, .12f, 0, .50f);
    m.quad({x0 + L * .66f, yW0, -wwF}, {x0 + L * .66f, yW0, wwF}, {x0 + L * .58f, yW1, wwF * .90f}, {x0 + L * .58f, yW1, -wwF * .90f});
    m.quad({x0 + L * .58f, yW1, -wwF * .90f}, {x0 + L * .58f, yW1, wwF * .90f}, {x0 + L * .66f, yW0, wwF}, {x0 + L * .66f, yW0, -wwF});
    for (float side : {-1.f, 1.f}) {
      vec3 a{x0 + L * .66f, yW0, side * wwF}, b1{x0 + L * .58f, yW1, side * wwF * .90f}, c{x0 + L * .48f, yW0 + .16f, side * wwR},
          d{x0 + L * .48f, yW0 - .02f, side * wwR};
      m.quad(d, a, b1, c);
      m.quad(c, b1, a, d);
    }
    m.st = S(0xc8ced4, M_METAL, .20f, 0, .90f);
    m.cyl({x0 + L * .58f, yW1, -wwF * .90f}, {x0 + L * .58f, yW1, wwF * .90f}, .018f, .018f, 5, false);
    for (float side : {-1.f, 1.f}) {
      m.cyl({x0 + L * .66f, yW0, side * wwF}, {x0 + L * .58f, yW1, side * wwF * .90f}, .018f, .018f, 5, false);
      m.cyl({x0 + L * .58f, yW1, side * wwF * .90f}, {x0 + L * .48f, yW0 + .16f, side * wwR}, .016f, .016f, 5, false);
      float w1 = wcHullW(.70f, B, full, stern) - .10f, w2 = wcHullW(.92f, B, full, stern) - .06f;
      float y1 = gunY + sheer * .49f, y2 = gunY + sheer * .85f;
      m.cyl({x0 + L * .70f, y1 + .16f, side * w1}, {x0 + L * .92f, y2 + .18f, side * w2}, .014f, .014f, 5, false);
      m.cyl({x0 + L * .70f, y1, side * w1}, {x0 + L * .70f, y1 + .16f, side * w1}, .014f, .014f, 4, false);
      m.cyl({x0 + L * .92f, y2, side * w2}, {x0 + L * .92f, y2 + .18f, side * w2}, .014f, .014f, 4, false);
    }
    wcOutboard(m, prop, x0, gunY - .04f, 0x1c1e22, stripeC, .95f);
    wcHardware(m, L, B, gunY, sheer, full, stern, true);
    return;
  }

  if (kind == 2) {
    // ---- 2. CENTER-CONSOLE UTILITY SKIFF ----
    const float gunY = .72f, soleY = .26f, sheer = .26f, full = .58f, stern = .84f;
    const unsigned hullC = 0xeae5d8, stripeC = 0x224a38;
    const float cx = x0 + L * .49f, cyTop = soleY + 1.04f;
    b.o.floorY = soleY;
    b.o.helm = {cx - .40f, cyTop - .14f, -.04f};
    b.o.helmR = .17f;

    wcSmallHull(m, L, B, gunY, soleY, .48f, .42f, sheer, full, stern, .74f, .08f, .16f, hullC, stripeC, 0x3a1c1a, 0xf2f0ea, 0xd8d6ce, hi ? 10 : 6);
    m.st = S(0xe2dfd6, M_PLAIN, .55f);
    m.bbox({x0 + L * .77f, gunY + sheer * .58f, -.38f}, {x0 + L * .90f, gunY + sheer * .58f + .03f, .38f});
    // Center console
    m.st = S(0xf0eee6, M_CARPAINT, .36f);
    m.roundBox({cx, (soleY + cyTop) * .5f, 0}, {.36f, (cyTop - soleY) * .5f, .38f}, .06f);
    m.st = S(0x1c2026, M_PLAIN, .44f);
    m.bbox({cx - .37f, cyTop - .24f, -.30f}, {cx - .30f, cyTop - .04f, .30f});
    m.ball({cx + .05f, cyTop + .04f, 0}, {.055f, .045f, .055f}, 6, 4);
    wcSteeringHelm(m, {cx - .40f, cyTop - .14f, -.04f}, .17f);
    // Console windscreen + grab rail
    m.st = S(0x203440, M_METAL, .12f, 0, .50f);
    m.quad({cx + .26f, cyTop, -.33f}, {cx + .26f, cyTop, .33f}, {cx + .08f, cyTop + .36f, .30f}, {cx + .08f, cyTop + .36f, -.30f});
    m.quad({cx + .08f, cyTop + .36f, -.30f}, {cx + .08f, cyTop + .36f, .30f}, {cx + .26f, cyTop, .33f}, {cx + .26f, cyTop, -.33f});
    m.st = S(0xc8ced4, M_METAL, .20f, 0, .90f);
    m.cyl({cx + .06f, cyTop + .42f, -.34f}, {cx + .06f, cyTop + .42f, .34f}, .018f, .018f, 5, false);
    for (float side : {-1.f, 1.f}) m.cyl({cx + .24f, cyTop - .02f, side * .36f}, {cx + .06f, cyTop + .42f, side * .34f}, .018f, .018f, 5, false);
    // Leaning-post helm bench
    float hx = cx - .80f;
    m.st = S(0xc4cad0, M_METAL, .24f, 0, .88f);
    for (float side : {-1.f, 1.f}) {
      m.cyl({hx, soleY, side * .36f}, {hx, soleY + .68f, side * .36f}, .020f, .020f, 5, false);
      m.cyl({hx - .16f, soleY + .68f, side * .36f}, {hx - .18f, soleY + .96f, side * .36f}, .018f, .018f, 5, false);
    }
    m.st = S(0xf0ece2, M_CLOTH, .72f);
    m.roundBox({hx, soleY + .72f, 0}, {.18f, .07f, .42f}, .04f);
    m.roundBox({hx - .18f, soleY + .96f, 0}, {.06f, .08f, .40f}, .03f);
    // Forward cooler seat + life ring
    m.st = S(0xf4f4f0, M_PLAIN, .42f);
    m.roundBox({cx + .56f, soleY + .24f, 0}, {.19f, .22f, .36f}, .04f);
    m.st = S(stripeC, M_CLOTH, .74f);
    m.roundBox({cx + .56f, soleY + .48f, 0}, {.19f, .04f, .35f}, .02f);
    wcLifeRing(m, {cx, soleY + .56f, .41f}, true, .20f);
    wcOutboard(m, prop, x0, gunY - .02f, 0xeae8e0, stripeC, 1.05f);
    wcHardware(m, L, B, gunY, sheer, full, stern, true);
    return;
  }

  if (kind == 3) {
    // ---- 3. COMPACT DAYSAILER / HARBOR SLOOP ----
    const float gunY = .76f, soleY = .28f, sheer = .30f, full = .48f, stern = .74f;
    const unsigned hullC = 0x1d3557, stripeC = 0xf2f0ea, sailC = 0xf4f0e4;
    const float mastX = x0 + L * .56f, mastTop = gunY + L * 1.02f;
    b.o.floorY = soleY;
    b.o.helm = {x0 + L * .26f, gunY + .10f, .10f};
    b.o.helmR = .14f;

    wcSmallHull(m, L, B, gunY, soleY, .56f, .62f, sheer, full, stern, .42f, .06f, .18f, hullC, stripeC, 0x3a1a18, 0xf2f0ea, 0xb49668, hi ? 10 : 6);
    for (float side : {-1.f, 1.f}) {
      float wb = wcHullW(.24f, B, full, stern) - .20f;
      m.st = S(0xb89664, M_WOOD, .76f);
      m.bbox({x0 + L * .08f, soleY + .32f, side > 0 ? wb - .36f : -wb}, {x0 + L * .41f, soleY + .37f, side > 0 ? wb : -wb + .36f});
    }
    // Rudder post & varnished tiller
    m.st = S(0x8a562c, M_WOOD, .58f);
    m.cyl({x0 + L * .04f, soleY + .18f, 0}, {x0 + L * .04f, gunY + .08f, 0}, .038f, .034f, 6, false);
    m.cyl({x0 + L * .04f, gunY + .06f, 0}, {x0 + L * .26f, gunY + .10f, 0}, .026f, .020f, 6, false);
    // Low-profile cabin trunk
    const float cabW = B * .28f, cabH = .44f;
    m.st = S(0xf2f0e8, M_CARPAINT, .36f);
    m.roundBox({x0 + L * .58f, gunY + cabH * .5f + .04f, 0}, {L * .19f, cabH * .5f, cabW}, .10f);
    m.st = S(0x6e4424, M_WOOD, .68f);
    m.bbox({x0 + L * .39f, soleY + .30f, -.28f}, {x0 + L * .43f, gunY + cabH - .02f, .28f});
    m.st = S(0x182630, M_METAL, .14f, 0, .50f);
    for (float side : {-1.f, 1.f})
      for (float fx : {.51f, .64f})
        m.bbox({x0 + L * fx - .16f, gunY + .18f, side * (cabW + .005f) - .015f}, {x0 + L * fx + .16f, gunY + .34f, side * (cabW + .005f) + .015f});
    m.st = S(0x9a6838, M_WOOD, .66f);
    for (float side : {-1.f, 1.f})
      m.cyl({x0 + L * .46f, gunY + cabH + .08f, side * (cabW - .10f)}, {x0 + L * .70f, gunY + cabH + .08f, side * (cabW - .10f)}, .018f, .018f, 5, false);
    // Mast, spreaders, boom, hoisted mainsail & jib (billowed slightly for iconic harbor sloop silhouette)
    m.st = S(0xd4d8dc, M_METAL, .26f, 0, .85f);
    m.cyl({mastX, gunY + cabH, 0}, {mastX, mastTop, 0}, .055f, .036f, 7, false);
    float spY = lerp(gunY + cabH, mastTop, .54f);
    m.cyl({mastX, spY, -B * .32f}, {mastX, spY, B * .32f}, .018f, .018f, 5, false);
    const float boomY = gunY + cabH + .74f;
    m.cyl({mastX, boomY, 0}, {x0 + L * .12f, boomY + .06f, .08f}, .042f, .038f, 6, false);
    // Raised crisp dacron mainsail (double-sided curved patch)
    m.st = S(sailC, M_CLOTH, .82f);
    auto sailP = [&](float u, float v) {
      float x = lerp(mastX - .05f, lerp(x0 + L * .14f, mastX - .08f, v), u);
      float y = lerp(boomY + .05f, mastTop - .18f, v);
      float z = sinf(u * PI) * (1.f - v * .65f) * .28f;
      return vec3{x, y, z};
    };
    wcPatch(m, 4, 5, [&](float u, float v) { return sailP(u, v); });
    wcPatch(m, 4, 5, [&](float u, float v) { return sailP(1.f - u, v); });
    // Forestay, backstay, shrouds
    m.st = S(0xa2a8ac, M_METAL, .35f, 0, .8f);
    m.cyl({mastX, mastTop - .08f, 0}, {x0 + L * .96f, gunY + sheer, 0}, .011f, .011f, 4, false);
    m.cyl({mastX, mastTop - .08f, 0}, {x0 + L * .02f, gunY + .04f, 0}, .010f, .010f, 4, false);
    for (float side : {-1.f, 1.f}) {
      float wSh = wcHullW(.54f, B, full, stern) - .08f;
      m.cyl({mastX, mastTop - .08f, 0}, {x0 + L * .54f, gunY + sheer * .29f, side * wSh}, .010f, .010f, 4, false);
      float w1 = wcHullW(.82f, B, full, stern) - .08f;
      float y1 = gunY + sheer * .67f, yBow = gunY + sheer;
      m.st = S(0xc8ced4, M_METAL, .20f, 0, .90f);
      m.cyl({x0 + L * .82f, y1, side * w1}, {x0 + L * .82f, y1 + .36f, side * w1}, .015f, .015f, 4, false);
      m.cyl({x0 + L * .82f, y1 + .36f, side * w1}, {x0 + L * .97f, yBow + .40f, 0}, .015f, .015f, 4, false);
    }
    wcLifeRing(m, {x0 + L * .04f, gunY + .24f, wcHullW(.04f, B, full, stern) - .26f}, false, .21f);
    wcHardware(m, L, B, gunY, sheer, full, stern, false);
    return;
  }

  // ---- 4. CENTRAL PARK WOODEN ROWBOAT ----
  b.o.floorY = .02f;
  b.o.helm = {.28f, .48f, 0};
  b.o.helmR = .22f;
  b.o.helmTilt = .25f;
  const float X[] = {-1.7f, -1.1f, 0, 1.0f, 1.85f}, BW[] = {.45f, .62f, .68f, .52f, .04f}, T[] = {.40f, .34f, .32f, .38f, .52f};
  m.st = S(0x2a6a4a, M_CARPAINT, .48f);
  for (int i = 0; i < 4; i++)
    for (float side : {-1.f, 1.f}) {
      vec3 a{X[i], T[i], side * BW[i]}, b1{X[i + 1], T[i + 1], side * BW[i + 1]}, a2{X[i], -.12f, side * BW[i] * .55f},
          b2{X[i + 1], -.12f, side * BW[i + 1] * .55f};
      if (side > 0) {
        m.quad(a2, b2, b1, a);
        m.quad(a, b1, b2, a2);
      } else {
        m.quad(b2, a2, a, b1);
        m.quad(b1, a, a2, b2);
      }
    }
  // Bottom hull & transom
  for (int i = 0; i < 4; i++) m.quad({X[i], -.12f, -BW[i] * .55f}, {X[i + 1], -.12f, -BW[i + 1] * .55f}, {X[i + 1], -.12f, BW[i + 1] * .55f}, {X[i], -.12f, BW[i] * .55f});
  m.quad({X[0], -.12f, -.25f}, {X[0], -.12f, .25f}, {X[0], .40f, .45f}, {X[0], .40f, -.45f});
  m.quad({X[0], .40f, -.45f}, {X[0], .40f, .45f}, {X[0], -.12f, .25f}, {X[0], -.12f, -.25f});
  // Wooden floorboards & 3 thwarts (tapered to stay cleanly inside the hull)
  m.st = S(0x8a6a44, M_WOOD, .80f);
  m.bbox({-1.35f, -.02f, -.22f}, {1.05f, .02f, .22f});
  m.bbox({-1.20f - .13f, .22f, -.42f}, {-1.20f + .13f, .26f, .42f});
  m.bbox({-.13f, .22f, -.54f}, {.13f, .26f, .54f});
  m.bbox({.85f - .13f, .22f, -.40f}, {.85f + .13f, .26f, .40f});
  // Gunwale rim
  m.st = S(0x6e4e2e, M_WOOD, .75f);
  for (int i = 0; i < 4; i++)
    for (float side : {-1.f, 1.f}) m.cyl({X[i], T[i], side * BW[i]}, {X[i + 1], T[i + 1], side * BW[i + 1]}, .022f, .022f, 4, false);
  // Oars extending out through oarlocks
  m.st = S(0xb89662, M_WOOD, .72f);
  for (float side : {-1.f, 1.f}) {
    m.cyl({.26f, .46f, side * .22f}, {-.15f, .26f, side * 1.48f}, .022f, .020f, 5, false);
    m.box({-.18f, .24f, side * 1.56f}, {.065f, .012f, .22f});
  }
  // Bow mooring ring
  m.st = S(0x2a2d32, M_METAL, .4f, 0, .7f);
  m.ball({1.82f, .50f, 0}, {.04f, .04f, .04f}, 5, 4);
}
