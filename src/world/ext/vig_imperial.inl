#include "world/ext/casino_hotel.inl"

void vig_imperial_paint() {
  CasinoHotel::paint(CasinoHotel::IMPERIAL, "IMPERIAL", "THE VELVET ROOM", "BIG BAND   *   FRIDAY 9 PM");
}

void vig_imperial_build(bool nr) {
  CasinoHotel h(*this, nr, CasinoHotel::IMPERIAL, -2017.5f, -1822.5f);
  h.podium("Imperial Ledge");
  // Fluted shoulders rise to a gilt, backlit sunburst and a tapered beacon.
  h.tower(0, -3, 44, 28, 17.55f, 35, 0xb6ac98, M_FACADE, 5);
  h.tower(0, -3, 32, 22, 35.55f, 67, 0xd3c5a5, M_FACADE, 5);
  h.tower(0, -3, 23, 17, 67.55f, 81, 0xd3c5a5, M_FACADE, 5);
  h.tower(0, -3, 14, 12, 81.55f, 92, 0xbba27a, M_STONE);
  for (float s : {-1.f, 1.f}) {
    for (int i = -6; i <= 6; i++) {
      float height = 67 + ((i % 3) == 0 ? 2 : 0);
      h.box({i * 5.f, (height + 35) * .5f, -3 + s * 22.2f}, {.51f, (height - 35) * .5f, .57f}, h.stone);
      h.box({i * 5.f, height - .5f, -3 + s * 22.2f}, {.54f, .56f, .61f}, h.brass);
    }
    for (int i = -3; i <= 3; i++) h.box({s * 32.1f, 51.25f, -3 + 6.f * i}, {.53f, 15.75f, .6f}, h.stone);
    for (float x : {-20.f, -15.f, 15.f, 20.f}) h.box({x, 75, -3 + s * 17.24f}, {.68f, 7.5f, .6f}, h.stone);
    h.box({0, 75, -3 + s * 17.25f}, {13.6f, 3.4f, .35f}, h.brass);
    h.panel({0, 75, -3 + s * 17.66f}, {26.6f * s, 0, 0}, 6.25f, h.name[h.style]);
    h.panel({0, 87, -3 + s * 12.11f}, {9.2f * s, 0, 0}, 9.2f, h.crest[h.style]);
    for (float x : {10.f, 12.f, 14.f}) {
      float top = 32 - 1.6f * (x - 10);
      h.box({x * s, (top + 17) * .5f, 25.24f}, {.67f, (top - 17) * .5f, .53f}, h.brass);
      h.box({x * s, 12, 33.64f}, {.68f, 4.2f, .51f}, h.stone);
    }
    for (int i = 0; i < 3; i++) h.box({s * (11.f + 1.6f * i), 7.55f - .34f * i, 44.5f}, {.81f, 1.12f - .34f * i, .38f}, h.brass);
  }
  for (int i = 0; i < 4; i++) {
    float y = 92.5f + 2 * i;
    h.box({0, y + 1, -3}, {11 - 2.f * i, 1, 10 - 2.f * i}, i % 2 ? h.brass : h.accent, SF_METAL);
  }
  h.m.st = h.brass;
  h.m.cyl({0, 100, -3}, {0, 105, -3}, 2.4f, .2f, 8);
  h.m.st = h.lamp;
  h.m.ball({0, 104.9f, -3}, {.45f, .45f, .45f}, 6, 4);
  // Sunburst in relief above the portico.
  h.panel({0, 12.47f, 33.19f}, {7.f, 0, 0}, 7, h.crest[h.style]);
  for (int i = -7; i <= 7; i++) {
    float a = i * .19f;
    h.m.st = h.brass;
    h.m.cyl({4 * sinf(a), 12.5f + 4 * cosf(a), 33.37f}, {10 * sinf(a), 12.5f + 10 * cosf(a), 33.37f}, .12f, .25f, 5);
  }
}
