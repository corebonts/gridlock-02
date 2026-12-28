#include "world/ext/casino_hotel.inl"

void vig_royal_mariner_paint() {
  CasinoHotel::paint(CasinoHotel::MARINER, "ROYAL MARINER", "CAPTAIN'S TABLE", "SEAFOOD BUFFET   *   $12.95");
}

void vig_royal_mariner_build(bool nr) {
  CasinoHotel h(*this, nr, CasinoHotel::MARINER, -1650, -1957.5f);
  h.podium("Mariner Quay");
  const Finish enamel = S(0xece7d7, M_METAL, .42f, 0, .26f), vermilion = S(0x9f3023, M_METAL, .5f, 0, .33f);
  // A glazed bridge joins the two towers. Recessed white bands suggest the
  // promenade decks of an ocean liner, lit portholes facing the avenue.
  h.tower(0, -6, 14, 9, 46, 54, 0x366379, M_CURTAIN);
  h.box({0, 46, -6}, {14.1f, .42f, 9.55f}, enamel);
  for (float s : {-1.f, 1.f}) {
    h.box({0, 50, -6 + s * 9.15f}, {13, .12f + 3, .22f}, h.brass);
    h.panel({0, 50, -6 + s * 9.43f}, {25.4f * s, 0, 0}, 5.94f, h.name[h.style], .34f);
    float x = 32 * s;
    h.tower(x, -6, 18, 24, 17.55f, 68, 0x447585, M_CURTAIN, 0, 0xe3dccb);
    h.tower(x, -6, 15, 19, 68.55f, 73, 0x6a9a94, M_CURTAIN, 0, 0xe3dccb);
    for (float y : {20.f, 34.f, 45.f, 56.f, 65.f}) {
      h.box({x, y, -6}, {18.64f, .55f, 24.64f}, enamel);
      h.box({x, y - .68f, -6}, {18.29f, .19f, 24.29f}, h.accent);
    }
    for (float side : {-1.f, 1.f}) {
      for (float dz : {-23.f, 23.f}) h.box({x + side * 16.8f, 43, -6 + dz}, {1.45f, 25.5f, 1.35f}, enamel);
      h.box({x, 60, -6 + side * 24.4f}, {4.25f, 4.25f, .42f}, h.accent);
      h.panel({x, 60, -6 + side * 24.86f}, {8 * side, 0, 0}, 8, h.crest[h.style]);
    }
    h.box({x + s * 18.6f, 43, -6}, {.7f, 25.4f, 5.1f}, h.accent);
    for (float y : {28.f, 60.f}) h.panel({x + s * 19.35f, y, -6}, {0, 0, -8 * s}, 8, h.crest[h.style]);
    // Bridge wings, striped funnel and rigged signal mast.
    h.box({x, 74, -6}, {13, .75f, 14}, enamel, SF_METAL);
    h.m.st = vermilion;
    h.m.cyl({x, 74, -14}, {x, 79.8f, -14}, 4.2f, 3.8f, 14);
    h.m.st = enamel;
    h.m.cyl({x, 76.1f, -14}, {x, 77.45f, -14}, 4.12f, 4.02f, 14, false);
    h.m.st = h.dark;
    h.m.cyl({x, 79, -14}, {x, 80, -14}, 3.92f, 3.8f, 14);
    h.m.st = enamel;
    h.m.cyl({x, 74, 4}, {x, 82, 4}, .26f, .13f, 7);
    h.m.cyl({x - 4, 79, 4}, {x + 4, 79, 4}, .14f, .14f, 6);
    for (float u : {-1.f, 1.f}) h.m.cyl({x, 81.5f, 4}, {x + u * 11, 74.5f, 4}, .06f, .06f, 4, false);
    h.m.st = h.lamp;
    h.m.ball({x, 82, 4}, {.33f, .33f, .33f}, 6, 4);

    // Low, rounded ends of the casino deck.
    h.m.st = h.accent;
    h.m.cyl({x, 17.5f, 21}, {x, 23, 21}, 10, 10, nr ? 32 : 12);
    h.m.st = enamel;
    h.m.cyl({x, 22.4f, 21}, {x, 23.3f, 21}, 10.4f, 10.4f, nr ? 32 : 12);
    if (nr) {
      vec3 p = h.pos({x, 0, 21});
      solid(SOL_CYL, p, {10, 0, 10}, 0, p.y + 17, p.y + 23.3f, p.y + 23.3f, SF_METAL);
      for (int j = -4; j <= 4; j++) {
        float a = j * .33f;
        vec3 c{x, 20, 21}, d{sinf(a), 0, cosf(a)};
        h.m.st = h.brass;
        h.m.cyl(c + d * 9.9f, c + d * 10.15f, .93f, .93f, 12);
        h.m.st = h.lamp;
        h.m.cyl(c + d * 10.16f, c + d * 10.21f, .66f, .66f, 12);
      }
    }

    // Club flags at either end of the landing.
    float pilaster = s * 17;
    h.m.st = enamel;
    h.m.cyl({pilaster, 0, 42}, {pilaster, 14, 42}, .15f, .09f, 7);
    h.box({pilaster, .53f, 42}, {.46f, .53f, .46f}, h.accent, SF_METAL);
    h.panel({pilaster + s * 1.77f, 12.2f, 42}, {3.55f, 0, 0}, 3.55f, h.crest[h.style]);
    h.panel({pilaster + s * 1.77f, 12.2f, 42}, {-3.55f, 0, 0}, 3.55f, h.crest[h.style]);
  }

  h.box({0, 13.4f, 33.6f}, {9.5f, 4.55f, .49f}, h.accent);
  h.panel({0, 13.5f, 34.14f}, {8.5f, 0, 0}, 8.5f, h.crest[h.style]);
  for (float s : {-1.f, 1.f})
    for (int j = 0; j < 3; j++) h.box({s * (10.3f - j), 12 + j * 1.2f, 34.25f}, {4.f - j, .15f, .21f}, enamel);
}
