// ============================================================================
//  17i. LOST PROPERTY
//       Ten things the metro has lost since 1904, in rooms that passengers
//       never see. Each shows on the map once he has been close to it.
// ============================================================================
struct RelicDef {
  int stop;              // of metro::stopDefs()
  float ds, o;           // from the middle of its platforms, as in roomDefs()
  metro::SpaceKind room;
  float up;              // above the floor of that room
  const char *name, *sub;
};
// Saved by number: add at the end.
static const RelicDef RELICS[] = {
    {6, -31, -7.3f, metro::SP_PLATFORM, 0, "THE LAST TICKET", "30 St, punched on the 4th of May 1948 at 11:58 PM"},
    {6, 33, 7.3f, metro::SP_PLATFORM, 0, "AN ENAMEL SIGN", "NO SPITTING. Fine $500, when that was a house"},
    {6, 66.4f, -10.2f, metro::SP_CAMP, 0, "A BRAKEMAN'S LANTERN", "The Sleepers say: take it, we have a bulb now"},
    {0, -254, -10.9f, metro::SP_STORE, 0, "A BRASS CONTROLLER HANDLE", "Worn to the shape of one left hand"},
    {0, -257, -6.1f, metro::SP_YARD, metro::PIT_Y, "A MOTORMAN'S WATCH", "It fell into the pit in 1931 and runs four minutes slow"},
    {0, -233.5f, -11.f, metro::SP_STAFF, 0, "A LUNCH BOX", "Local 9, and half a sandwich nobody should open"},
    {4, -56, -7.2f, metro::SP_SIGNAL, 0, "A SIGNAL LENS", "The green that let the first train into Times Square"},
    {5, 96, -7.2f, metro::SP_POWER, 0, "A PORCELAIN INSULATOR", "600 volts never got past it"},
    {8, 42.5f, 10.f, metro::SP_GALLERY, 0, "A FERRY TOKEN", "Battery Point to the Island and back, 1926"},
    {1, 190, -7.2f, metro::SP_FAN, 0, "A CONDUCTOR'S CAP", "The fan had been wearing it"},
};
static const int RELIC_N = sizeof RELICS / sizeof *RELICS;
static_assert(RELIC_N <= 64, "a set has 64 places");

struct RelicsSaved {
  uint64_t found = 0, seen = 0;
  template <class V>
  void each(V &v) {
    v.set("metro_relics", found, RELIC_N);
    v.set("seen_metro_relics", seen, RELIC_N);
  }
  void mend() { seen |= found; }
};
struct Relics : Feature, RelicsSaved {
  using Saved = RelicsSaved;
  static constexpr unsigned COL = 0xd9a441;
  static const std::vector<vec3> &at() {  // on the floor; far below everything where the room is not built
    static const std::vector<vec3> v = [] {
      std::vector<vec3> p;
      const metro::Map &M = metro::map();
      for (const RelicDef &d : RELICS) {
        const metro::Stop &q = M.stop[d.stop];
        vec3 w{0, -1e6f, 0};
        for (const metro::Space &r : M.space)
          if (r.built && r.kind == d.room && r.line == q.def->line && r.holds(q.s + d.ds, d.o)) w = M.world(r.line, q.s + d.ds, d.o, r.floor(q.s + d.ds) + d.up);
        p.push_back(w);
      }
      return p;
    }();
    return v;
  }
  void step(float, bool able, bool) {
    if (hero.p.y > -3) {  // from the street the map shows what he has already seen
      for (int i = 0; i < RELIC_N; i++)
        if (seen >> i & 1 && !(found >> i & 1)) gDash.blip(at()[i], COL, BI_DOT, false, "LOST PROPERTY");
      return;
    }
    for (int i = 0; i < RELIC_N; i++) {
      if (found >> i & 1) continue;
      const vec3 p = at()[i];
      const float d2 = len2(p - hero.p);
      if (d2 < 32 * 32) seen |= 1ull << i;
      if (seen >> i & 1) gDash.blip(p, COL, BI_DOT, false, "LOST PROPERTY");
      if (!able || d2 > 9 || !near2(p, hero.p, 1.4f, 1.2f)) continue;
      found |= 1ull << i;
      const int n = __builtin_popcountll(found);
      places.pay(200);
      snd.play(SX_TAPE, .7f, 0, .9f);
      gDash.say(RELICS[i].name, RELICS[i].sub, COL, 5);
      if (n == RELIC_N) places.pay(5000, "The metro has its things back");
    }
  }
  // Small things, turning slowly. y from the floor.
  static void shape(MB &b, int i) {
    auto brass = [&] { b.st = S(0xc79a3c, M_METAL, .3f, 0, .7f); };
    switch (i) {
      case 0:
        b.st = S(0xd8b27a, M_PLAIN, .9f);
        b.box({0, 0, 0}, {.16f, .08f, .004f});
        b.st = S(0x7a2c22, M_PLAIN, .9f);
        for (float e : {-1.f, 1.f}) b.box({0, .045f, e * .006f}, {.13f, .012f, .002f});
        b.st = S(0x1c1c1e, M_PLAIN, .9f);
        for (float e : {-1.f, 1.f}) b.box({.11f, -.02f, e * .006f}, {.014f, .02f, .002f});
        break;
      case 1:
        b.st = S(0x23344e, M_METAL, .35f);
        b.box({0, 0, 0}, {.24f, .12f, .006f});
        b.st = S(0xf0e8d0, M_PLAIN, .4f);
        for (float e : {-1.f, 1.f})
          for (float y : {.045f, -.035f}) b.box({0, y, e * .008f}, {y > 0 ? .18f : .13f, .016f, .002f});
        break;
      case 2:
        b.st = S(0x2c2c2e, M_METAL, .5f);
        b.cyl({0, -.15f, 0}, {0, -.09f, 0}, .09f, .08f, 14);
        b.cyl({0, .08f, 0}, {0, .15f, 0}, .08f, .04f, 14);
        for (int k = 0; k < 4; k++) b.cyl({cosf(k * PI / 2) * .08f, -.09f, sinf(k * PI / 2) * .08f}, {cosf(k * PI / 2) * .08f, .08f, sinf(k * PI / 2) * .08f}, .006f, .006f, 5, false);
        b.st = S(vec3{1.f, .25f, .1f}, M_GLOW, .4f, .7f);
        b.cyl({0, -.09f, 0}, {0, .08f, 0}, .06f, .06f, 12, false);
        break;
      case 3:
        brass();
        b.cyl({0, -.12f, 0}, {0, .04f, 0}, .03f, .025f, 12);
        b.cyl({-.02f, .04f, 0}, {.2f, .05f, 0}, .02f, .014f, 10);
        b.st = S(0x3a2414, M_WOOD, .4f);
        b.ball({.2f, .1f, 0}, {.032f, .055f, .032f}, 10, 8);
        break;
      case 4:
        brass();
        b.cyl({0, 0, -.018f}, {0, 0, .018f}, .09f, .09f, 22);
        b.cyl({0, .09f, 0}, {0, .13f, 0}, .014f, .018f, 8);
        b.st = S(0xf2ecd8, M_PLAIN, .3f);
        b.cyl({0, 0, .0185f}, {0, 0, .022f}, .078f, .078f, 22);
        b.st = S(0x141414, M_PLAIN, .5f);
        b.box({.0f, .022f, .025f}, {.004f, .03f, .002f});
        b.box({.02f, 0, .025f}, {.024f, .004f, .002f});
        break;
      case 5:
        b.st = S(0x3f5a48, M_METAL, .5f);
        b.box({0, -.03f, 0}, {.17f, .08f, .08f});
        b.cyl({-.17f, .05f, 0}, {.17f, .05f, 0}, .08f, .08f, 16);
        b.st = S(0xa8adb0, M_METAL, .3f, 0, .6f);
        b.box({0, .145f, 0}, {.06f, .008f, .012f});
        for (float x : {-.1f, .1f}) b.box({x, .03f, .083f}, {.014f, .025f, .005f});
        break;
      case 6:
        b.st = S(0x24282a, M_METAL, .5f);
        b.cyl({0, 0, -.03f}, {0, 0, .01f}, .13f, .13f, 22);
        b.st = S(vec3{.1f, .9f, .45f}, M_GLOW, .2f, .45f);
        b.ball({0, 0, .005f}, {.105f, .105f, .05f}, 18, 10);
        break;
      case 7:
        b.st = S(0xe8e0d0, M_PLAIN, .15f);
        for (int k = 0; k < 4; k++) b.cyl({0, -.14f + k * .07f, 0}, {0, -.10f + k * .07f, 0}, .10f - k * .012f, .05f, 16);
        b.cyl({0, .11f, 0}, {0, .16f, 0}, .035f, .03f, 12);
        break;
      case 8:
        brass();
        b.cyl({0, 0, -.012f}, {0, 0, .012f}, .12f, .12f, 24);
        b.st = S(0x274a66, M_METAL, .35f);
        for (float e : {-1.f, 1.f}) b.box({0, -.02f, e * .0135f}, {.06f, .014f, .002f}), b.box({0, .02f, e * .0135f}, {.03f, .025f, .002f});
        break;
      default:
        b.st = S(0x1c2c4a, M_CLOTH, .8f);
        b.cyl({0, -.03f, 0}, {0, .05f, 0}, .11f, .14f, 18, false);
        b.cyl({0, .05f, 0}, {0, .08f, 0}, .14f, .10f, 18);
        b.st = S(0x101012, M_PLAIN, .25f);
        b.box({.11f, -.035f, 0}, {.06f, .006f, .085f});
        brass();
        b.box({.128f, .02f, 0}, {.006f, .02f, .03f});
    }
  }
  void draw(MB &b, const Snap &s, const View &v) const {
    if (replay.on) return;
    for (int i = 0; i < RELIC_N; i++) {
      const vec3 p = at()[i];
      if (found >> i & 1 || len2(p - v.eye) > 40 * 40) continue;
      b.X = mTrans(p + vec3{0, .9f + .05f * sinf(s.t * 2 + i), 0}) * mYaw(s.t * 1.1f + i) * mScale(1.5f);
      shape(b, i);
      b.X = mTrans(p + vec3{0, .03f, 0});
      b.st = S(COL, M_GLOW, .5f, .5f);
      for (int k = 0; k < 16; k++) {
        const float a = TAU * k / 16, e = TAU * (k + 1) / 16;
        b.quad({cosf(e) * .30f, 0, sinf(e) * .30f}, {cosf(e) * .34f, 0, sinf(e) * .34f}, {cosf(a) * .34f, 0, sinf(a) * .34f}, {cosf(a) * .30f, 0, sinf(a) * .30f});
      }
      b.X = mat4();
    }
  }
  std::vector<FeatureStat> stats() const {
    const int n = __builtin_popcountll(found);
    return {{"Lost property of the metro", fmt("%d / %d", n, RELIC_N), (float)n / RELIC_N, COL, "METRO RELICS"}};
  }
};
SHARED Relics relics;
