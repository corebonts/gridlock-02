#include "world/ext/casino_hotel.inl"

void vig_golden_cavalier_paint() {
  CasinoHotel::paint(CasinoHotel::CAVALIER, "GOLDEN CAVALIER", "CROWN BALLROOM", "MAGIC REVUE   *   TWO SHOWS");
}

void vig_golden_cavalier_build(bool nr) {
  CasinoHotel h(*this, nr, CasinoHotel::CAVALIER, -1832.5f, -1957.5f);
  h.podium("Cavalier Coping");
  const Finish copper = S(0x404c44, M_METAL, .54f, 0, .52f);
  // Brick wings with paired cupolas, carved cornices and a central hotel.
  h.tower(0, -5, 50, 24, 17.55f, 29, 0x8e3f36, M_FACADE, 3);
  h.tower(0, -5, 30, 20, 29.55f, 51, 0x90412e, M_FACADE, 3);
  h.tower(0, -5, 18, 14, 51.55f, 60, 0xc3b28e, M_STONE);
  for (float s : {-1.f, 1.f}) {
    h.box({0, 55.8f, -5 + s * 14.1f}, {15, 3.64f, .3f}, h.brass);
    h.panel({0, 55.8f, -5 + s * 14.48f}, {29.4f * s, 0, 0}, 6.82f, h.name[h.style]);
    for (int i = -3; i <= 3; i++) {
      float x = 9.4f * i;
      h.box({x, 40, -5 + s * 20.3f}, {.65f, 10.5f, .5f}, h.stone);
      for (float y : {30.f, 49.94f}) h.box({x, y, -5 + s * 20.57f}, {1, .63f, .69f}, h.brass);
    }
    for (float z : {-23.f, 13.f}) h.box({30.2f * s, 40, z}, {.53f, 10.5f, .76f}, h.stone);
    for (float z : {-26.f, 16.f}) {
      float x = 46 * s;
      h.m.st = h.stone;
      h.m.cyl({x, 17, z}, {x, 33, z}, 7.5f, 7.5f, nr ? 20 : 10);
      h.m.st = h.brass;
      for (float y : {19.f, 28.f, 32.f}) h.m.cyl({x, y, z}, {x, y + .75f, z}, 8, 8, nr ? 20 : 10);
      h.m.st = h.accent;
      h.m.cyl({x, 33, z}, {x, 40, z}, 7.65f, 2.1f, nr ? 20 : 10);
      h.m.st = h.brass;
      h.m.cyl({x, 40, z}, {x, 44, z}, 2.1f, .26f, 8);
      h.m.ball({x, 44, z}, {.65f, .65f, .65f}, 6, 4);
      if (nr) {
        vec3 p = h.pos({x, 0, z});
        solid(SOL_CYL, p, {7.55f, 0, 7.55f}, 0, p.y + 17, p.y + 33, p.y + 33, SF_CONCRETE);
        for (int i = 0; i < 12; i++) {
          float a = i * TAU / 12;
          vec3 n{sinf(a), 0, cosf(a)}, right{cosf(a), 0, -sinf(a)}, c = vec3{x, 22, z} + n * 7.55f;
          h.m.st = h.glass;
          h.m.quad(c - right, c + right, c + right + vec3{0, 4, 0}, c - right + vec3{0, 4, 0});
          h.m.st = h.brass;
          h.m.cyl(c, c + vec3{0, 4, 0}, .06f, .06f, 5);
        }
      }
    }
    for (float dx : {16.f, 19.f}) {
      h.column(dx * s, 36, 13, .83f);
      h.box({dx * s, 13.6f, 35}, {1.25f, .65f, 2.3f}, h.stone);
    }
  }

  // A gilded dome on an octagonal drum. Its lantern is visible from River Road.
  h.box({0, 61, -5}, {17, .5f, 13}, copper, SF_METAL);
  h.m.st = h.brass;
  h.m.cyl({0, 61.5f, -5}, {0, 64, -5}, 8.5f, 7.3f, 16);
  h.m.cyl({0, 64, -5}, {0, 66, -5}, 7.3f, 4.5f, 16);
  h.m.cyl({0, 66, -5}, {0, 67, -5}, 4.5f, 1.3f, 16);
  h.m.st = h.lamp;
  h.m.cyl({0, 67, -5}, {0, 68, -5}, 1.1f, 1.1f, 8);
  // Gabled portico in limestone with a deep red tympanum and gilt crown.
  h.box({0, 14.48f, 35}, {21, .48f, 2.7f}, h.stone);
  h.box({0, 13.76f, 35}, {20.5f, .22f, 2.55f}, h.brass);
  h.m.st = h.accent;
  h.m.quad({-21, 14.96f, 37.42f}, {21, 14.96f, 37.42f}, {.1f, 23, 37.42f}, {-.1f, 23, 37.42f});
  h.m.quad({21, 14.96f, 32.95f}, {-21, 14.96f, 32.95f}, {-.1f, 23, 32.95f}, {.1f, 23, 32.95f});
  for (float s : {-1.f, 1.f}) {
    vec3 a{0, 23, 35}, b{s * 21, 14.96f, 35};
    strut(h.m, a, b, .6f, 5.5f);
    h.m.st = h.brass;
    h.m.cyl(a + vec3{0, 0, 2.72f}, b + vec3{0, 0, 2.72f}, .23f, .23f, 7);
    h.m.st = h.stone;
  }
  h.panel({0, 17.7f, 37.55f}, {5.4f, 0, 0}, 5.4f, h.crest[h.style]);
}
