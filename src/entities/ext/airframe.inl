template <class Builder>
void buildAircraft(Builder& b, const VehSpec& s, bool jet, bool trainer) {
  MB m(&b.o.body);
  float l = s.half.x, w = s.half.z, h = s.cy, y = h + (trainer ? .56f : -.23f);
  auto skin = S(jet ? 0x828e94 : trainer ? 0xeee9da : 0xb3231b, M_METAL, .42f);
  auto stripe = S(jet ? 0x293841 : trainer ? 0x154572 : 0xffe6af, M_METAL, .35f);
  m.st = skin;
  m.cyl({-l, h, 0}, {-.24f * l, h, 0}, jet ? .49f : .15f, .68f, 20);
  m.cyl({-.24f * l, h, 0}, {l * .55f, h, 0}, .68f, .55f, 20);
  m.cyl({l * .55f, h, 0}, {l, h, 0}, .55f, jet ? .04f : .31f, 20);
  m.st = S(0x203448, M_METAL, .14f, 0, .45f);
  m.roundBox({.22f * l, h + .51f, 0}, {.24f * l, .44f, .56f}, .35f);
  m.st = stripe;
  m.box({.15f * l, h + .67f, 0}, {.034f, .29f, .575f});
  for (float a : {-1.f, 1.f}) {
    m.st = stripe;
    m.box({.08f * l, h - .08f, a * .626f}, {.32f * l, .072f, .035f});
    for (int i = 0; i < 2; i++) {
      float span = i ? w * .42f : w, x = i ? -.78f * l : .085f * l, z = a * span;
      float root = i ? .55f : jet ? 2.45f : .93f, tip = root * (jet ? .24f : .61f);
      float end = x - (jet ? root * .88f : .25f);
      vec3 p{x - root, y, 0}, q{x + root, y, 0}, r{end + tip, y + .14f, z}, t{end - tip, y + .14f, z}, d{0, .13f, 0};
      if (i) {
        p.y = q.y = h;
        r.y = t.y = h + .06f;
      }
      if (a > 0) {
        std::swap(p, q);
        std::swap(r, t);
      }
      m.st = skin;
      m.quad(p, q, r, t);
      m.quad(t - d, r - d, q - d, p - d);
      m.quad(p, t, t - d, p - d);
      m.quad(r, q, q - d, r - d);
      m.st = stripe;
      m.quad(t, r, r - d, t - d);
      if (!i) {
        m.st = S(a > 0 ? 0x26df61 : 0xff3120, M_GLOW, .5f, .9f);
        m.box({end, y + .08f, z}, {.17f, .08f, .055f});
      }
    }
    m.st = stripe;
    if (trainer) m.cyl({0, h - .45f, a * .4f}, {0, y, a * w * .62f}, .04f, .04f, 7);
    if (jet) {
      m.cyl({-1, y - .28f, a * 3}, {1, y - .28f, a * 3}, .17f, .17f, 10);
      m.cyl({1, y - .28f, a * 3}, {1.6f, y - .28f, a * 3}, .17f, 0, 10);
      m.box({0, y - .15f, a * 3}, {.45f, .13f, .06f});
    }
  }
  for (int j = 0; j < 14; j++) {
    float u = j / 14.f;
    m.st = j > 10 ? stripe : skin;
    m.box({l * (-.74f - .16f * u), h + .15f + j * .14f, 0}, {l * (.21f - .13f * u), .075f, .075f});
  }
  if (jet) {
    m.st = S(0x252b30, M_METAL);
    m.cyl({-l - .23f, h, 0}, {-l, h, 0}, .42f, .5f, 18);
    m.st = S(0xff9330, M_GLOW, .4f, .9f);
    m.cyl({-l - .24f, h, 0}, {-l, h, 0}, .35f, .35f, 16);
  } else {
    MB prop(&b.o.part[VP_BUMP_F]);
    prop.st = stripe;
    prop.box({0, 0, 0}, {.045f, 1.15f, .087f});
    prop.cyl({0, 0, 0}, {.4f, 0, 0}, .22f, .02f, 12);
  }
  MB gear(&b.o.part[VP_BUMP_R]);
  for (float a : {-1.f, 0.f, 1.f}) {
    vec3 hub{a == 0 ? s.axF : s.axR, .3f, a * s.track}, z{0, 0, .115f};
    gear.st = stripe;
    gear.cyl(hub, {hub.x, h - .24f, hub.z * .19f}, .059f, .082f, 8);
    gear.st = S(0x161719, M_RUBBER);
    gear.cyl(hub - z, hub + z, .30f, .30f, 14);
    gear.st = S(0xabafb1, M_METAL);
    gear.cyl(hub - z * 1.1f, hub + z * 1.1f, .15f, .15f, 12);
  }
}
