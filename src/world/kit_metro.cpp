#include "world/kit.h"
#include "world/metro_style.inl"

// Everything below the street is made here, from the rooms of metro::map(). Three layers:
//   MetroDig::shell     floor, walls and ceiling of any room, open wherever another room or a flight of stairs touches it
//   tunnel, platform, hall, gallery, plant...   what belongs into each kind of room
//   MetroStyle          which tiles, columns, lamps, signs and pieces a station gets
// Inside, x runs along the line, y up and z to its right; (s, o, y) is turned into the world by at().
namespace gridlock_kit_impl {
using metro::Space;
using MetroArt = Kit::MetroArt;

static unsigned blend(unsigned a, unsigned b, float t) { return Kit::hex(Kit::mix3(a, b, t)); }
// ---- signs and mosaics ---------------------------------------------------------
static void metroMotif(Paint &p, MetroMotif k, float x, float y, float r, unsigned a, unsigned b) {
  auto at = [&](float u, float v) { return vec2{x + u * r, y + v * r}; };
  auto dot_ = [&](unsigned c, float u, float v, float rx, float ry) { p.disc(c, x + u * r, y + v * r, rx * r, ry * r); };
  auto bar = [&](unsigned c, float u0, float v0, float u1, float v1, float w) { p.line(c, x + u0 * r, y + v0 * r, x + u1 * r, y + v1 * r, w * r); };
  switch (k) {
    case MO_LEAF:
      for (int i = -2; i <= 2; i++) {
        const float t = i * .62f, s = .9f - .12f * abs(i);
        p.poly(i & 1 ? b : a, {at(0, -.35f), at(sinf(t - .2f) * s * .62f, cosf(t - .2f) * s * .62f - .2f), at(sinf(t) * s, cosf(t) * s - .2f), at(sinf(t + .2f) * s * .62f, cosf(t + .2f) * s * .62f - .2f)});
      }
      bar(a, 0, -.9f, 0, -.2f, .1f);
      break;
    case MO_HARP:
      bar(a, -.55f, -.8f, -.55f, .75f, .13f);
      bar(a, -.55f, -.8f, .6f, .45f, .16f);
      p.poly(a, {at(-.62f, .8f), at(-.2f, .62f), at(.2f, .78f), at(.66f, .55f), at(.6f, .38f), at(.15f, .56f), at(-.2f, .42f), at(-.55f, .6f)});
      for (int i = 0; i < 6; i++) bar(b, -.36f + i * .16f, .5f, -.36f + i * .16f, -.56f + i * .18f, .03f);
      break;
    case MO_SHIP:
      p.poly(a, {at(-.85f, -.35f), at(.85f, -.25f), at(.6f, -.72f), at(-.55f, -.72f)});
      p.poly(a, {at(.55f, -.3f), at(.9f, .02f), at(.9f, -.26f)});
      for (int i = -1; i <= 1; i++) {
        bar(a, i * .46f, -.3f, i * .46f, .8f - .2f * abs(i), .06f);
        p.poly(b, {at(i * .46f - .22f, -.16f), at(i * .46f + .2f, -.16f), at(i * .46f + .3f, .2f), at(i * .46f + .18f, .55f - .16f * abs(i)), at(i * .46f - .18f, .55f - .16f * abs(i)), at(i * .46f - .08f, .2f)});
      }
      for (int i = 0; i < 6; i++) dot_(b, -.8f + i * .32f, -.82f, .16f, .06f);
      break;
    case MO_MASK:
      for (float s : {-1.f, 1.f}) {
        const unsigned c = s < 0 ? a : b;
        dot_(c, s * .36f, s * -.12f + .06f, .44f, .6f);
        for (float e : {-1.f, 1.f}) dot_(0x1a1210, s * .36f + e * .16f, s * -.12f + .2f, .09f, .06f);
        for (int i = -3; i <= 3; i++) dot_(0x1a1210, s * .36f + i * .07f, s * -.12f - .24f + s * (.10f - i * i * .018f), .06f, .05f);
      }
      break;
    case MO_STAR:
      Kit::star(p, a, x, y, r * .95f, 8, .5f);
      Kit::star(p, b, x, y, r * .55f, 8, .5f, PI / 2 + PI / 8);
      break;
    case MO_HORSE:
      p.poly(a, {at(-.5f, -.85f), at(.55f, -.85f), at(.4f, -.2f), at(.28f, .3f), at(.3f, .82f), at(.1f, .55f), at(-.28f, .42f), at(-.72f, -.06f), at(-.6f, -.26f), at(-.18f, -.08f), at(-.4f, -.5f)});
      for (int i = 0; i < 5; i++) dot_(b, .36f + .03f * i, .5f - i * .26f, .10f, .15f);
      dot_(0x1a1210, -.12f, .22f, .06f, .06f);
      break;
    case MO_BRICK:
      for (int j = 0; j < 5; j++)
        for (int i = 0; i < 3; i++)
          if (const float u = -.72f + i * .56f + (j & 1) * .28f; u + .48f < .95f) p.fill((i + j) % 3 ? a : b, x + u * r, y + (-.8f + j * .33f) * r, .48f * r, .26f * r);
      break;
    case MO_FERRY:
      p.poly(a, {at(-.95f, -.2f), at(.95f, -.2f), at(.75f, -.6f), at(-.75f, -.6f)});
      p.fill(b, x - .62f * r, y - .18f * r, 1.24f * r, .3f * r);
      p.fill(a, x - .36f * r, y + .14f * r, .72f * r, .2f * r);
      p.fill(b, x - .1f * r, y + .34f * r, .2f * r, .46f * r);
      for (int i = 0; i < 5; i++) dot_(0x1a1210, -.44f + i * .22f, -.03f, .07f, .07f);
      for (int i = 0; i < 6; i++) dot_(b, -.8f + i * .32f, -.76f, .16f, .06f);
      break;
    case MO_GEAR:
      for (int i = 0; i < 10; i++) {
        const float t = TAU * i / 10;
        p.poly(a, {at(cosf(t - .16f) * .6f, sinf(t - .16f) * .6f), at(cosf(t - .1f) * .95f, sinf(t - .1f) * .95f), at(cosf(t + .1f) * .95f, sinf(t + .1f) * .95f), at(cosf(t + .16f) * .6f, sinf(t + .16f) * .6f)});
      }
      dot_(a, 0, 0, .7f, .7f);
      dot_(b, 0, 0, .34f, .34f);
      break;
    case MO_ZODIAC:
      p.ring(a, x, y, r * .86f, r * .08f);
      for (int i = 0; i < 12; i++) Kit::star(p, i & 1 ? a : b, x + cosf(i * 2.4f) * r * (.2f + .05f * i), y + sinf(i * 2.4f) * r * (.2f + .05f * i), r * (i & 1 ? .13f : .2f), 4, .3f);
      break;
    case MO_BRIDGE:
      bar(a, -.95f, -.35f, .95f, -.35f, .1f);
      for (float s : {-.45f, .45f}) bar(a, s, -.75f, s, .7f, .12f);
      for (int i = 0; i < 12; i++) {
        const float u0 = -.9f + i * .15f, u1 = u0 + .15f;
        auto h = [](float u) { const float d = fabsf(fabsf(u) - .45f) / .45f; return .66f - .85f * (1 - (1 - d) * (1 - d)); };
        bar(b, u0, h(u0), u1, h(u1), .05f);
      }
      break;
    case MO_TULIP:
      bar(b, 0, -.9f, 0, .05f, .09f);
      p.poly(b, {at(0, -.8f), at(-.6f, -.2f), at(-.2f, -.35f)});
      p.poly(b, {at(0, -.8f), at(.6f, -.2f), at(.2f, -.35f)});
      p.poly(a, {at(0, -.1f), at(-.42f, .15f), at(-.46f, .85f), at(-.2f, .5f), at(0, .92f), at(.2f, .5f), at(.46f, .85f), at(.42f, .15f)});
      break;
  }
}
// The joints between the little stones, over everything painted so far.
static void metroJoints(Paint &p, float step) {
  for (float x = step; x < p.w; x += step) p.fill(0x141210, x, 0, 1, p.h, .30f);
  for (float y = step; y < p.h; y += step) p.fill(0x141210, 0, y, p.w, 1, .30f);
}
static std::string metroCaps(const char *s) {
  std::string t(s);
  for (char &c : t) c = (char)toupper(c);
  return t;
}
// Where a flight of stairs comes up, as people say it.
static std::string metroCorner(const metro::WayDef &w) {
  const vec3 p = metro::map().world(w.line, w.s, w.o, 0);
  const int n = (int)roundf(47 - p.z / ST_P);
  const char *av = w.line == metro::LN_C ? "LEXINGTON AV" : w.line == metro::LN_B ? "42 ST" : fabsf(p.x - bwayX(p.z)) < 16 && p.z > -900 && p.z < 1000 ? "BROADWAY" : p.x < 400 ? "8 AV" : "6 AV";
  return fmt("%s & %s%d ST", av, p.x < avX(A5) ? "W " : "E ", n);
}
void Kit::paintMetro() {
  auto &A = gAtlas;
  const metro::Map &M = metro::map();
  tMtStop.assign(metro::stopDefs().size(), {});
  tMtExit.assign(metro::wayDefs().size(), {});
  for (const Space &q : M.space)
    if (q.built && q.kind == metro::SP_PLATFORM && tMtStop[q.stop].tablet.z == 0) {
      const metro::StopDef &d = metro::stopDefs()[q.stop];
      const MetroStyle &y = metroStyle(d.look);
      const metro::LineDef &l = metro::lineDefs()[d.line];
      const unsigned soft = blend(y.ground, y.ink, .35f);
      MetroArt &a = tMtStop[q.stop];
      a.tablet = A.add(640, 200, [&](Paint &p) {
        p.all(y.trim);
        p.fill(y.ground, 12, 12, 616, 176);
        p.frame(y.ink, 21, 4);
        p.frame(soft, 29, 3);
        for (float x : {78.f, 562.f}) {
          p.disc(soft, x, 100, 46);
          p.disc(y.ground, x, 100, 41);
          metroMotif(p, y.motif, x, 100, 36, y.ink, y.trim);
        }
        p.text(d.name, F_COPPER, 84, 320, 118, y.ink, 380);
        p.text(d.sub, F_COPPER, 26, 320, 54, y.trim, 380);
        metroJoints(p, 6);
      });
      a.frieze = A.add(256, 64, [&](Paint &p) {
        p.all(y.ground);
        p.fill(y.trim, 0, 0, 256, 6);
        p.fill(y.trim, 0, 58, 256, 6);
        for (int i = 0; i < 4; i++) {
          const float x = i * 64.f;
          switch (y.frieze) {
            case MZ_KEY:
              p.fill(y.ink, x, 14, 64, 6);
              p.fill(y.ink, x + 6, 14, 6, 36);
              p.fill(y.ink, x + 6, 44, 46, 6);
              p.fill(y.ink, x + 46, 26, 6, 24);
              p.fill(y.ink, x + 24, 26, 28, 6);
              break;
            case MZ_CHECK:
              for (int j = 0; j < 8; j++)
                for (int k = 0; k < 4; k++)
                  if ((j + k) & 1) p.fill(k & 1 ? y.ink : y.trim, x + j * 8, 16 + k * 8, 8, 8);
              break;
            case MZ_WAVE:
              for (int j = 0; j < 16; j++) p.disc(j & 1 ? y.ink : soft, x + 2 + j * 4, 32 + 12 * sinf(TAU * (j + .5f) / 16), 5);
              break;
            case MZ_DIAMOND:
              p.poly(y.ink, {{x + 32, 12}, {x + 58, 32}, {x + 32, 52}, {x + 6, 32}});
              p.poly(y.trim, {{x + 32, 20}, {x + 47, 32}, {x + 32, 44}, {x + 17, 32}});
              break;
            case MZ_STRIPE:
              p.fill(y.ink, x, 14, 64, 10);
              p.fill(soft, x, 28, 64, 8);
              p.fill(y.ink, x, 40, 64, 10);
              break;
            case MZ_BULBS:
              for (int j = 0; j < 2; j++) {
                p.disc(soft, x + 16 + j * 32, 32, 15);
                p.disc(y.ink, x + 16 + j * 32, 32, 9);
              }
              break;
          }
        }
        metroJoints(p, 6);
      });
      a.badge = A.add(256, 256, [&](Paint &p) {  // a round picture on tiles of the wall's own colour
        p.disc(y.trim, 128, 128, 126);
        p.disc(y.ground, 128, 128, 114);
        p.ring(y.ink, 128, 128, 105, 4);
        metroMotif(p, y.motif, 128, 128, 88, y.ink, y.trim);
        for (float v = 6; v < 256; v += 6) {
          const float w = sqrtf(std::max(0.f, 126.f * 126 - (v - 128) * (v - 128)));
          p.fill(0x141210, 128 - w, v, 2 * w, 1, .28f);
          p.fill(0x141210, v, 128 - w, 1, 2 * w, .28f);
        }
      });
      a.number = A.add(160, 128, [&](Paint &p) {
        p.all(0x141414);
        p.fill(0xffffff, 0, 112, 160, 4);
        std::string n(d.name);
        if (const size_t k = n.find(' '); k != std::string::npos && isdigit((unsigned char)n[0])) {
          p.text(n.substr(0, k).c_str(), F_HELV, 74, 80, 66, 0xffffff, 148);
          p.text("Street", F_HELV, 24, 80, 19, 0xffffff, 148);
        } else
          p.text(d.name, F_HELV, 40, 80, 56, 0xffffff, 148);
      });
      a.head = A.add(576, 112, [&](Paint &p) {
        p.all(0x141414);
        p.fill(0xffffff, 0, 98, 576, 4);
        p.text(fmt("%s Station", d.name).c_str(), F_HELV, 50, 20, 62, 0xffffff, 440, -1);
        p.text("Enter with token or fare card", F_HELV, 20, 20, 20, 0xffffff, 440, -1);
        metroBullet(p, l, 522, 50, 36);
      });
      for (int dir = 0; dir < 2; dir++) {  // 0: trains the way s grows. Named after the last stop that way
        const metro::StopDef *end = nullptr;
        float best = 0;
        for (const metro::Stop &t : M.stop)
          if (t.def->line == d.line && !(t.def->flags & metro::ST_CLOSED))
            if (const float ds = (t.s - M.stop[q.stop].s) * (dir ? -1 : 1); ds >= best) best = ds, end = t.def;
        const bool last = end == &d || !end;
        a.hang[dir] = A.add(640, 100, [&](Paint &p) {
          p.all(0x141414);
          p.fill(0xffffff, 0, 88, 640, 4);
          metroBullet(p, l, 54, 44, 34);
          p.text(last ? "Last stop" : d.line == metro::LN_B ? (dir ? "Westbound" : "Eastbound") : dir ? "Uptown" : "Downtown", F_HELV, 36, 106, 58, 0xffffff, 500, -1);
          p.text(last ? "All passengers must leave the train" : fmt("to %s, %s", end->name, end->sub).c_str(), F_HELV, 24, 106, 22, 0xd8d8d4, 510, -1);
        });
      }
    }
  for (size_t i = 0; i < tMtExit.size(); i++)
    if (M.wayBuilt[i] && metro::wayDefs()[i].kind != metro::WAY_HATCH)
      tMtExit[i] = A.add(512, 88, [&](Paint &p) {
        p.all(0xb3201c);
        p.fill(0xffffff, 0, 76, 512, 4);
        p.text("Exit", F_HELV, 50, 20, 38, 0xffffff, 120, -1);
        p.text(metroCorner(metro::wayDefs()[i]).c_str(), F_HELV, 32, 142, 38, 0xffffff, 356, -1);
      });
  paintMetroMaps();
  // ---- machines and boards
  tMtCola = A.add(256, 512, [&](Paint &p) {
    p.all(0xb01c1c);
    p.fill(0xf6efe0, 14, 300, 228, 190);
    p.disc(0xd8302a, 128, 396, 84);
    p.text("Zip", F_BRUSH, 84, 128, 418, 0xffffff, 180);
    p.text("Cola", F_BRUSH, 56, 128, 362, 0xffffff, 180);
    for (int i = 0; i < 6; i++) {
      static const unsigned c[] = {0xd8302a, 0x2c7a3c, 0xe0902a, 0x6a3a8a, 0xe8e4d8, 0x2a5a9a};
      p.fill(0x1a1a1c, 166, 246 - i * 26.f, 66, 22);
      p.fill(c[i], 169, 249 - i * 26.f, 60, 16);
    }
    p.fill(0x0c0c0e, 24, 30, 124, 62);
    p.frame(0x6a1010, 6, 5);
    p.text("ICE COLD", F_IMPACT, 32, 88, 244, 0xf6efe0, 130);
    p.text("$1.00", F_IMPACT, 40, 88, 190, 0xffd84a, 130);
  });
  tMtSnack = A.add(256, 512, [&](Paint &p) {
    p.all(0x24282e);
    p.fill(0x0d0f12, 16, 110, 170, 384);
    Rng r(41);
    for (int i = 0; i < 6; i++)
      for (int j = 0; j < 5; j++) {
        const float x = 22 + j * 33.f, y = 122 + i * 62.f;
        p.fill(blend(0xc03020, j % 2 ? 0xe0b030 : 0x3060a8, r.f()), x, y, 26, r.r(34, 46));
        p.fill(0xf4efe0, x + 4, y + 14, 18, 9);
        p.fill(0x50565e, x - 3, y - 6, 33, 4);
      }
    p.fill(0x9aa0a4, 196, 300, 46, 70);
    for (int i = 0; i < 9; i++) p.disc(0x24282e, 206 + (i % 3) * 13.f, 314 + (i / 3) * 20.f, 5);
    p.fill(0x0c0c0e, 200, 240, 38, 12);
    p.fill(0x0c0c0e, 26, 26, 150, 54);
    p.text("SNAX", F_IMPACT, 30, 219, 440, 0xffd84a, 56);
  });
  tMtVend = A.add(320, 512, [&](Paint &p) {  // where the fare cards come from
    p.all(0xb9bec0);
    p.fill(0xe0a21a, 0, 430, 320, 82);
    p.text("FARE CARDS", F_HELV, 42, 160, 484, 0x141414, 290);
    p.text("CASH AND CARDS", F_HELV, 20, 160, 448, 0x141414, 290);
    p.fill(0x1a1c1e, 26, 250, 176, 156);
    p.fill(0x1f4a8c, 34, 258, 160, 140);
    p.text("TOUCH", F_HELV, 30, 114, 350, 0xffffff, 150);
    p.text("TO BEGIN", F_HELV, 22, 114, 318, 0xffe27a, 150);
    p.fill(0x2f7a4a, 220, 330, 76, 76);
    p.text("CARD", F_HELV, 20, 258, 388, 0xffffff, 70);
    p.fill(0x0c0c0e, 230, 350, 56, 8);
    p.fill(0xc8302a, 220, 236, 76, 78);
    p.text("BILLS", F_HELV, 20, 258, 296, 0xffffff, 70);
    p.fill(0x0c0c0e, 230, 256, 56, 9);
    p.fill(0x0c0c0e, 60, 60, 200, 74);
    p.text("CHANGE & CARD", F_HELV, 18, 160, 152, 0x141414, 200);
  });
  tMtHose = A.add(224, 288, [&](Paint &p) {
    p.all(0x9c1c18);
    p.fill(0x2a1210, 20, 60, 184, 200);
    p.ring(0xd8cfb8, 112, 160, 70, 16);
    p.ring(0xc8bda2, 112, 160, 46, 14);
    p.ring(0xd8cfb8, 112, 160, 24, 10);
    p.fill(0xb08d48, 104, 64, 16, 60);
    p.text("FIRE HOSE", F_HELV, 26, 112, 34, 0xffffff, 190);
  });
  tMtClock = A.add(256, 256, [&](Paint &p) {
    p.all(0x141414);
    p.disc(0xf6f2e2, 128, 128, 120);
    for (int i = 0; i < 60; i++) {
      const float t = TAU * i / 60, r0 = i % 5 ? 108 : 94;
      p.line(0x141414, 128 + sinf(t) * r0, 128 + cosf(t) * r0, 128 + sinf(t) * 114, 128 + cosf(t) * 114, i % 5 ? 2 : 6);
    }
    p.text("METRO", F_HELV, 20, 128, 84, 0x8a8678, 100);
  });
  tMtHere = A.add(256, 64, [&](Paint &p) {
    p.all(0xc81e1a);
    p.frame(0xffffff, 4, 3);
    p.text("YOU ARE HERE", F_HELV, 32, 128, 32, 0xffffff, 232);
  });
  auto plate = [&](int w, int h, unsigned bg, unsigned fg, const char *s, const char *sub, const char *font = F_HELV) {
    return A.add(w, h, [&](Paint &p) {
      p.all(bg);
      p.frame(fg, 5, 3);
      p.text(s, font, h * (*sub ? .44f : .55f), w * .5f, h * (*sub ? .62f : .5f), fg, w - 26.f);
      if (*sub) p.text(sub, F_HELV, h * .17f, w * .5f, h * .22f, fg, w - 26.f);
    });
  };
  tMtToken = plate(512, 96, 0x141414, 0xffffff, "TOKENS & FARE CARDS", "FARE $1.50     NO BILLS OVER $20");
  tMtFare = plate(320, 64, 0x1f5a3c, 0xffffff, "ENTER", "ONE FARE PER PERSON");
  tMtDanger = plate(320, 160, 0xf4f0e2, 0xb3141b, "DANGER", "THIRD RAIL ALIVE - KEEP OFF THE TRACKS", F_IMPACT);
  tMtStaff = plate(256, 96, 0xf4f0e2, 0x1c2c4a, "NO ENTRY", "AUTHORIZED PERSONNEL ONLY");
  tMtPhone = plate(192, 96, 0x1846a0, 0xffffff, "EMERGENCY", "TELEPHONE - POWER OFF");
  tMtExitUp = plate(320, 80, 0xb3201c, 0xffffff, "EMERGENCY EXIT", "");
  tMtWayOut = plate(320, 64, 0xb3201c, 0xffffff, "EXIT TO STREET", "");
  tMtDoNot = plate(256, 128, 0xe8b020, 0x141414, "STOP", "DO NOT ENTER OR CROSS TRACKS", F_IMPACT);
  tMtNews = plate(512, 80, 0x8c1c1c, 0xffe9a8, "UNDERGROUND NEWS", "PAPERS  *  CANDY  *  COLD SODA  *  LOTTO", F_COPPER);
  tMtShine = plate(256, 96, 0x3a2414, 0xf0c860, "SHOE SHINE", "BOOTS $4   LACES $2", F_ROCK);
  tMtPhoto = plate(256, 96, 0xe8e4f4, 0xb02a80, "PHOTOS", "4 POSES  $3  -  READY IN 4 MINUTES", F_FUTURA);
  tMtFlower = plate(320, 80, 0x1f5a3c, 0xf7e4b0, "FLOWERS", "ROSES $10 A DOZEN", F_BRUSH);
  tMtVolt = plate(192, 192, 0xe8b020, 0x141414, "600 V", "HIGH VOLTAGE", F_IMPACT);
  tMtYard = plate(640, 112, 0x1f3a5c, 0xf4f0e2, "NORTHWOOD YARD", "ALL PERSONS MUST SIGN IN WITH THE YARDMASTER", F_COPPER);
  tMtSlow = plate(160, 128, 0xe8b020, 0x141414, "5", "MILES AN HOUR", F_HELV);
  for (int i = 0; i < 4; i++) tMtTrackNo[i] = plate(128, 128, 0xf4f0e2, 0x1c1c1e, fmt("%d", i + 1).c_str(), "TRACK");
  tMtGang = plate(384, 80, 0xd8a61c, 0x1c1c1e, "TRACK GANG 9", "DO NOT COUPLE - MEN AT WORK");
  tMtSleep = A.add(512, 192, [&](Paint &p) {
    p.all(0x5f5044);
    p.text("THE SLEEPERS", F_MARK, 66, 256, 120, 0xe8d9a8, 480);
    p.text("no stairs - no rent - no last train", F_MARK, 30, 256, 52, 0xc9805a, 470);
  });
  auto old = [&](int i, unsigned bg, unsigned fg, unsigned hot, const char *font, const char *big, const char *mid, const char *low) {  // enamel and paper of 1948
    tMtOld[i] = A.add(480, 240, [&](Paint &p) {
      p.all(blend(bg, 0x6c5c40, .35f));
      p.frame(blend(hot, 0x5c4c34, .4f), 8, 7);
      p.text(big, font, 74, 240, 156, blend(fg, 0x6c5c40, .2f), 440);
      p.text(mid, F_COPPER, 30, 240, 94, blend(hot, 0x5c4c34, .3f), 430);
      p.text(low, F_COPPER, 20, 240, 50, blend(fg, 0x6c5c40, .35f), 430);
      Rng r((uint32_t)i * 7 + 3);
      for (int j = 0; j < 26; j++) p.disc(blend(0x4a3422, bg, r.r(.1f, .6f)), r.r(4, 476), r.chance(.6f) ? r.r(0, 26) : r.r(0, 240), r.r(2, 9));  // rust
    });
  };
  old(0, 0xe6d6a8, 0x8c1c1c, 0x8c1c1c, F_BRUSH, "Zip Cola", "FIVE CENTS", "AT EVERY STAND IN THE METRO");
  old(1, 0x24463a, 0xf0e2b4, 0xd8a63c, F_ROCK, "HAT WEEK", "MCMXLVIII", "A GENTLEMAN IS KNOWN BY HIS BRIM");
  old(2, 0xd8c08a, 0x23344e, 0xa8481c, F_COPPER, "DR. PELL'S", "LIVER SALTS", "FOR THE MORNING AFTER THE NIGHT TRAIN");
  old(3, 0x23344e, 0xf0e2b4, 0xc8502c, F_FUTURA, "BEACON RADIO", "HEAR THE SERIES AT HOME", "$19.95 - EASY TERMS - 34 ST");
  tMtSoon = plate(320, 128, 0x1f5a3c, 0xffffff, "OPENING SOON", "PARDON OUR APPEARANCE");
  tMtPassage.assign(metro::roomDefs().size(), {});
  for (size_t i = 0; i < metro::roomDefs().size(); i++)
    if (const metro::RoomDef &d = metro::roomDefs()[i]; d.kind == metro::SP_PASSAGE)
      for (const metro::Space &q : metro::map().space)
        if (q.built && q.kind == metro::SP_PASSAGE && q.name == d.name && q.stop == d.stop) tMtPassage[i] = plate(512, 80, 0x141414, 0xffffff, d.name, "");
  tMtWet = plate(128, 160, 0xe8b81c, 0x141414, "WET", "FLOOR");
  tMtClosed = plate(256, 72, 0xe08a20, 0x141414, "CLOSED", "FOR REPAIRS");
  for (int i = 0; i < metro::SPACE_N; i++) tMtRoom[i] = plate(256, 64, 0xf4f0e2, 0x1c1c1e, metroCaps(metro::SP_NAME[i]).c_str(), "");
}

// What of a mesh lies between two heights.
}  // namespace gridlock_kit_impl
Mesh slabOf(const Mesh &m, float y0, float y1, bool both) {
  Mesh o;
  for (size_t j = 0; j + 2 < m.i.size(); j += 3) {
    Vtx p[8], q[8];
    int n = 3;
    for (int l = 0; l < 3; l++) p[l] = m.v[m.i[j + (size_t)l]];
    for (int e = 0; e < 2 && n > 2; e++) {  // first the part above y0, of that the one below y1
      int k = 0;
      for (int l = 0; l < n; l++) {
        const Vtx &a = p[l], &b = p[(l + 1) % n];
        const float da = e ? y1 - a.p.y : a.p.y - y0, db = e ? y1 - b.p.y : b.p.y - y0;
        if (da >= 0) q[k++] = a;
        if (da * db < 0) {
          const float u = da / (da - db);
          Vtx c = a;
          c.p = lerp(a.p, b.p, u);
          c.n = norm(lerp(a.n, b.n, u));
          c.uv = a.uv + (b.uv - a.uv) * u;
          q[k++] = c;
        }
      }
      n = k;
      std::copy(q, q + k, p);
    }
    for (int side = 0; side < (both ? 2 : 1) && n > 2; side++) {
      const uint32_t v0 = (uint32_t)o.v.size();
      for (int l = 0; l < n; l++) {
        Vtx c = p[l];
        if (side) {  // the inside lies a little further in, and in the dark
          c.p -= c.n * .004f;
          c.n = -c.n;
          for (int x = 0; x < 3; x++) c.c[x] = (uint8_t)(c.c[x] * .45f);
          if (c.m[0] == M_SIGN || c.m[0] == M_GLOW) c.m[0] = M_PLAIN, c.m[2] = 0;
        }
        o.v.push_back(c);
      }
      for (int l = 2; l < n; l++) {
        o.i.push_back(v0);
        o.i.push_back(v0 + (uint32_t)(side ? l : l - 1));
        o.i.push_back(v0 + (uint32_t)(side ? l - 1 : l));
      }
    }
  }
  return o;
}
namespace gridlock_kit_impl {
// ---- the builder -------------------------------------------------------------------
struct MetroDig {
  Kit &k;
  const metro::Map &M;
  const int line;
  const float a, b;  // the piece being built; things belong to the piece their middle lies in
  const bool fine;
  MB m;
  std::vector<const Space *> all;
  MetroDig(Kit &kit, int l, float s0, float s1, bool f) : k(kit), M(metro::map()), line(l), a(s0), b(s1), fine(f), m(kit.mb()) {
    for (const Space &q : M.space)
      if (q.built && q.line == l && q.s1 > a - 20 && q.s0 < b + 20) all.push_back(&q);
  }
  bool mine(float s) const { return s >= a && s < b; }
  // ---- things that break
  bool wreckable = false;  // only what is built for a tile of the metro: nobody would know of the others
  // Whatever is built while one of these lives is one thing that can be broken (struct Fitting). Its wreck is made from it here.
  struct Wreckable {
    MetroDig &d;
    FitKind kind;
    unsigned tint;
    size_t v, i, gv, gi, sol, light;
    bool keep = false;  // not after all
    Wreckable(MetroDig &dig, FitKind kd, unsigned col) : d(dig), kind(kd), tint(col), v(d.k.mesh.v.size()), i(d.k.mesh.i.size()), gv(d.k.glass.v.size()), gi(d.k.glass.i.size()), sol(d.k.sol.size()), light(d.k.lights.size()) {}
    Wreckable(const Wreckable &) = delete;
    ~Wreckable() {
      if (keep || !d.wreckable || d.k.mesh.i.size() == i) return;
      Fitting f;
      f.kind = kind;
      f.tint = tint;
      auto take = [](const Mesh &from, size_t v0, size_t i0, Fitting::Part &to) {
        to.v0 = (uint32_t)v0;
        to.mesh.v.assign(from.v.begin() + (long)v0, from.v.end());
        for (size_t j = i0; j < from.i.size(); j++) to.mesh.i.push_back(from.i[j] - (uint32_t)v0);
      };
      take(d.k.mesh, v, i, f.whole);
      take(d.k.glass, gv, gi, f.glass);
      vec3 lo{1e9f, 1e9f, 1e9f}, hi = -lo;
      for (const Vtx &q : f.whole.mesh.v) lo = {std::min(lo.x, q.p.x), std::min(lo.y, q.p.y), std::min(lo.z, q.p.z)}, hi = {std::max(hi.x, q.p.x), std::max(hi.y, q.p.y), std::max(hi.z, q.p.z)};
      f.c = (lo + hi) * .5f;
      f.h = (hi - lo) * .5f;
      f.hp = FIT_HP[kind];
      f.sol0 = (int)sol, f.nsol = (int)(d.k.sol.size() - sol);
      f.light0 = (int)light, f.nlight = (int)(d.k.lights.size() - light);
      d.wreck(f, lo, hi);
      d.k.fits.push_back(std::move(f));
    }
  };
  // Stones, tiles and splinters on the floor in the colours of what stood there.
  static void heap(MB &w, const Mesh &from, vec3 c, float rx, float rz, int n, float size, Rng &r) {
    for (int j = 0; j < n; j++) {
      const float t = r.r(0, TAU), u = sqrtf(r.f());
      const Vtx &q = from.v[(size_t)r.i((int)from.v.size())];
      const bool clad = q.m[0] != M_SIGN && q.m[0] != M_GLOW && r.chance(.6f);
      w.st = S(clad ? vec3{q.c[0] / 255.f, q.c[1] / 255.f, q.c[2] / 255.f} * .8f : rgb(0x827a6c), M_ROCK, .95f);
      const float k = size * r.r(.45f, 1.2f) * (1.25f - u * .6f);
      w.X = mTrans(c + vec3{cosf(t) * u * rx, k * .3f + (1 - u) * size * r.f(), sinf(t) * u * rz}) * mQuat(qaxis(norm(vec3{r.r(-1, 1), 1.4f, r.r(-1, 1)}), r.r(0, TAU)));
      w.box({0, 0, 0}, {k, k * r.r(.3f, .6f), k * r.r(.5f, .9f)});
    }
    w.X = mat4();
  }
  static void add(Mesh &to, const Mesh &m) {
    const uint32_t v0 = (uint32_t)to.v.size();
    to.v.insert(to.v.end(), m.v.begin(), m.v.end());
    for (uint32_t j : m.i) to.i.push_back(v0 + j);
  }
  void wreck(Fitting &f, vec3 lo, vec3 hi) const {
    Mesh &o = f.wreck.mesh;
    const Mesh &m0 = f.whole.mesh;
    MB w(&o);
    Rng r((uint32_t)(f.c.x * 13 + f.c.z * 31 + f.c.y * 7));
    switch (f.kind) {
      case FIT_COLUMN:
      case FIT_POST: {
        const bool stone = f.kind == FIT_COLUMN;
        const float cut[2] = {lo.y + r.r(.32f, .62f), hi.y - r.r(.18f, .36f)};
        add(o, slabOf(m0, lo.y, cut[0], true));
        add(o, slabOf(m0, cut[1], hi.y, true));
        for (int e = 0; e < 2; e++) {
          const float s = e ? -1.f : 1.f, base = e ? hi.y : lo.y, rim = fabsf(cut[e] - base);
          if (!stone) {  // torn steel, bent over
            w.st = S(f.tint, M_METAL, .7f);
            for (int j = 0; j < 3; j++) {
              const vec3 a{f.c.x + (j - 1) * .07f, cut[e] - s * .03f, f.c.z + r.r(-.08f, .08f)}, b = a + vec3{r.r(-.16f, .16f), s * r.r(.08f, .24f), r.r(-.2f, .2f)};
              w.cyl(a, b, .03f, .012f, 4);
            }
            continue;
          }
          // the concrete breaks unevenly, and its bars stick out
          static const int N = 11;
          const float rad = .215f;
          vec3 q[N];
          for (int j = 0; j < N; j++) {
            const float t = TAU * j / N, k = rad * r.r(.8f, 1.02f);
            q[j] = {f.c.x + cosf(t) * k, base + s * (rim + r.r(-.03f, .20f)), f.c.z + sinf(t) * k};
          }
          const vec3 mid{f.c.x, base + s * (rim + r.r(.08f, .24f)), f.c.z};
          w.st = S(0x877f72, M_ROCK, .96f);
          for (int j = 0; j < N; j++) {
            const vec3 a = q[j], b = q[(j + 1) % N], out{(a.x + b.x) / 2 - f.c.x, 0, (a.z + b.z) / 2 - f.c.z};
            w.quadFacing({a.x, base + s * (rim - .06f), a.z}, {b.x, base + s * (rim - .06f), b.z}, b, a, out);
            w.quadFacing(a, b, mid, lerp(a, mid, .5f), {0, s, 0});
          }
          w.st = S(0x6a3c22, M_METAL, .85f);
          for (int j = 0; j < 6; j++) {
            const float t = TAU * (j + .3f) / 6;
            const vec3 a{f.c.x + cosf(t) * .15f, base + s * (rim - .05f), f.c.z + sinf(t) * .15f}, b = a + vec3{r.r(-.05f, .05f), s * r.r(.22f, .4f), r.r(-.05f, .05f)}, c = b + vec3{cosf(t) * r.r(.02f, .22f), s * r.r(-.06f, .16f), sinf(t) * r.r(.02f, .22f)};
            w.cyl(a, b, .011f, .011f, 5, false);
            w.cyl(b, c, .011f, .009f, 5);
          }
        }
        if (stone) heap(w, m0, {f.c.x, lo.y, f.c.z}, .95f, .95f, 30, .13f, r);
        break;
      }
      case FIT_LAMP: {  // what held the light stays and hangs crooked
        const float t = r.chance(.5f) ? r.r(.07f, .16f) : 0;
        const vec3 pin{f.c.x - (f.h.x > f.h.z ? f.h.x : 0), hi.y, f.c.z - (f.h.x > f.h.z ? 0 : f.h.z)};
        const mat4 X = mTrans(pin) * mQuat(qaxis(f.h.x > f.h.z ? vec3{0, 0, -1} : vec3{1, 0, 0}, f.h.y < .2f ? t : 0)) * mTrans(-pin);
        for (size_t j = 0; j + 2 < m0.i.size(); j += 3) {
          if (m0.v[m0.i[j]].m[0] == M_GLOW) continue;
          for (int l = 0; l < 3; l++) {
            Vtx q = m0.v[m0.i[j + (size_t)l]];
            q.p = xform(X, q.p), q.n = xdir(X, q.n);
            o.i.push_back((uint32_t)o.v.size());
            o.v.push_back(q);
          }
        }
        break;
      }
      case FIT_SIGN:  // the rods it hung on, or the top of its frame
        add(o, slabOf(m0, hi.y - .1f, hi.y, true));
        break;
      case FIT_FENCE:
        add(o, slabOf(m0, lo.y, lo.y + .17f, true));
        break;
      default: {  // the foot of it, and a heap
        add(o, slabOf(m0, lo.y, lo.y + std::min(.24f, f.h.y * .5f) * r.r(.7f, 1.1f), true));
        const int n = f.kind == FIT_BENCH ? 9 : f.kind == FIT_GATE ? 8 : 30;
        heap(w, m0, {f.c.x, lo.y, f.c.z}, f.h.x * .95f, f.h.z * .95f, n, f.kind == FIT_BENCH ? .06f : .1f, r);
        break;
      }
    }
  }
  // ---- places
  // A point beside the line. Between two corners of it everything runs straight, so pieces that share a corner fit without a gap.
  vec3 at(float s, float o, float y) const {
    const metro::Line &l = M.line[line];
    size_t i = std::upper_bound(l.d.begin(), l.d.end(), s) - l.d.begin();
    i = std::max<size_t>(1, std::min(i, l.d.size() - 1));
    auto dir = [&](size_t j) { return norm(flat(l.p[j] - l.p[j - 1])); };
    auto corner = [&](size_t j) {
      const vec3 u = dir(std::max<size_t>(1, j)), v = dir(std::min(j + 1, l.p.size() - 1)), h = norm(u + v);
      return l.p[j] + vec3{-h.z, 0, h.x} * (o / std::max(dot(h, u), .5f));
    };
    vec3 p = lerp(corner(i - 1), corner(i), (s - l.d[i - 1]) / std::max(l.d[i] - l.d[i - 1], 1e-4f));
    p.y = y;
    return p;
  }
  float yaw(float s) const {
    const vec3 d = M.frame(line, s).d;
    return atan2f(d.z, d.x);
  }
  // Where a stretch has to be cut because the line bends.
  std::vector<float> cuts(float s0, float s1) const {
    const metro::Line &l = M.line[line];
    std::vector<float> c{s0};
    for (size_t i = 1; i + 1 < l.p.size(); i++)
      if (l.d[i] > s0 + .01f && l.d[i] < s1 - .01f && dot(norm(l.p[i] - l.p[i - 1]), norm(l.p[i + 1] - l.p[i])) < .999999f) c.push_back(l.d[i]);
    c.push_back(s1);
    return c;
  }
  // ---- faces, with the texture running along the line
  void face(vec3 p0, vec3 p1, vec3 p2, vec3 p3, vec2 t0, vec2 t1, vec2 t2, vec2 t3, vec3 to) {
    if (dot(cross(p2 - p0, p3 - p1), to) < 0) std::swap(p1, p3), std::swap(t1, t3);
    const vec3 n = norm(cross(p2 - p0, p3 - p1));
    const uint32_t i = m.vert(p0, n, t0);
    m.vert(p1, n, t1);
    m.vert(p2, n, t2);
    m.vert(p3, n, t3);
    m.tri(i, i + 1, i + 2);
    m.tri(i, i + 2, i + 3);
  }
  // A wall along the line at o, seen from the side `to` (-1 left, +1 right). Heights at its two ends.
  void side(float o, float to, float s0, float s1, float ya0, float ya1, float yb0, float yb1) {
    if (s1 - s0 < .002f) return;
    const auto c = cuts(s0, s1);
    for (size_t i = 1; i < c.size(); i++) {
      const float u = (c[i - 1] - s0) / (s1 - s0), v = (c[i] - s0) / (s1 - s0), y0 = lerp(ya0, yb0, u), y1 = lerp(ya0, yb0, v), y2 = lerp(ya1, yb1, v), y3 = lerp(ya1, yb1, u);
      const vec3 r = M.frame(line, (c[i - 1] + c[i]) / 2).r;
      face(at(c[i - 1], o, y0), at(c[i], o, y1), at(c[i], o, y2), at(c[i - 1], o, y3), {c[i - 1], y0}, {c[i], y1}, {c[i], y2}, {c[i - 1], y3}, r * to);
    }
  }
  void side(float o, float to, float s0, float s1, float y0, float y1) {
    if (y1 - y0 > .002f) side(o, to, s0, s1, y0, y1, y0, y1);
  }
  // A wall across the line, seen looking down it (to = -1) or back (+1).
  void across(float s, float to, float o0, float o1, float y0, float y1) {
    if (o1 - o0 < .002f || y1 - y0 < .002f) return;
    face(at(s, o0, y0), at(s, o1, y0), at(s, o1, y1), at(s, o0, y1), {o0, y0}, {o1, y0}, {o1, y1}, {o0, y1}, M.frame(line, s).d * to);
  }
  // Floor (to = 1) or ceiling (to = -1), which may climb.
  void level(float to, float s0, float s1, float o0, float o1, float ya, float yb) {
    if (s1 - s0 < .002f || o1 - o0 < .002f) return;
    const auto c = cuts(s0, s1);
    for (size_t i = 1; i < c.size(); i++) {
      const float y0 = lerp(ya, yb, (c[i - 1] - s0) / (s1 - s0)), y1 = lerp(ya, yb, (c[i] - s0) / (s1 - s0));
      face(at(c[i - 1], o0, y0), at(c[i], o0, y1), at(c[i], o1, y1), at(c[i - 1], o1, y0), {c[i - 1], o0}, {c[i], o0}, {c[i], o1}, {c[i - 1], o1}, {0, to, 0});
    }
  }
  enum { BACK = 1, AHEAD = 2, BELOW = 4, ABOVE = 8, LEFT = 16, RIGHT = 32 };  // faces to leave out
  void bar(float s0, float s1, float o0, float o1, float y0, float y1, int skip = 0) {
    if (!(skip & BACK)) across(s0, -1, o0, o1, y0, y1);
    if (!(skip & AHEAD)) across(s1, 1, o0, o1, y0, y1);
    if (!(skip & BELOW)) level(-1, s0, s1, o0, o1, y0, y0);
    if (!(skip & ABOVE)) level(1, s0, s1, o0, o1, y1, y1);
    if (!(skip & LEFT)) side(o0, -1, s0, s1, y0, y1);
    if (!(skip & RIGHT)) side(o1, 1, s0, s1, y0, y1);
  }
  // The same as something to bump into.
  void block(float s0, float s1, float o0, float o1, float y0, float y1, int surf = SF_CONCRETE, bool thin = false) {
    if (!fine || s1 - s0 < .01f) return;
    const auto c = cuts(s0, s1);
    for (size_t i = 1; i < c.size(); i++) {
      const float s = (c[i - 1] + c[i]) / 2;
      const vec3 p = at(s, (o0 + o1) / 2, 0), e = at(c[i], (o0 + o1) / 2, 0) - at(c[i - 1], (o0 + o1) / 2, 0);
      k.solid(SOL_BOX, p, {len(e) / 2 + (c.size() > 2 ? .03f : 0.f), 0, (o1 - o0) / 2}, atan2f(e.z, e.x), y0, y1, y1, surf, thin);
    }
  }
  void ramp(float s0, float s1, float o0, float o1, float ya, float yb, float down, float up = 0, int surf = SF_CONCRETE, bool thin = false) {
    if (fine) k.slope(at(s0, (o0 + o1) / 2, ya), at(s1, (o0 + o1) / 2, yb), (o1 - o0) / 2, down, up, surf, thin);
  }
  // A frame for something that stands or hangs somewhere: x along the line, z to the right, or both turned round.
  MB spot(float s, float o, float y, bool turned = false, float more = 0) const {
    MB q = k.mb();
    q.X = mAt(at(s, o, y), yaw(s) + (turned ? PI : 0) + more);
    return q;
  }
  void lump(const MB &q, vec3 lo, vec3 hi, int surf = SF_METAL, bool thin = true) {
    if (!fine) return;
    const vec3 c = xform(q.X, (lo + hi) * .5f), d = xdir(q.X, {1, 0, 0});
    k.solid(SOL_BOX, c, (hi - lo) * .5f, atan2f(d.z, d.x), c.y - (hi.y - lo.y) / 2, c.y + (hi.y - lo.y) / 2, c.y + (hi.y - lo.y) / 2, surf, thin);
  }
  void light(float s, float o, float y, vec3 col, float r) {
    if (fine) k.lights.push_back({at(s, o, y), col, r, {0, 0, 0}, 0});
  }

  // ---- a rectangle with rectangles taken out of it
  struct Rect {
    float u0, v0, u1, v1;
  };
  static std::vector<Rect> carve(Rect d, const std::vector<Rect> &holes) {
    std::vector<float> u{d.u0, d.u1}, v{d.v0, d.v1};
    for (const Rect &h : holes) {
      for (float x : {h.u0, h.u1})
        if (x > d.u0 + .002f && x < d.u1 - .002f) u.push_back(x);
      for (float y : {h.v0, h.v1})
        if (y > d.v0 + .002f && y < d.v1 - .002f) v.push_back(y);
    }
    auto tidy = [](std::vector<float> &w) {
      std::sort(w.begin(), w.end());
      w.erase(std::unique(w.begin(), w.end(), [](float p, float q) { return q - p < .002f; }), w.end());
    };
    tidy(u);
    tidy(v);
    std::vector<Rect> out;
    for (size_t j = 0; j + 1 < v.size(); j++) {
      const size_t row = out.size();
      for (size_t i = 0; i + 1 < u.size(); i++) {
        const float x = (u[i] + u[i + 1]) / 2, y = (v[j] + v[j + 1]) / 2;
        if (std::any_of(holes.begin(), holes.end(), [&](const Rect &h) { return x > h.u0 && x < h.u1 && y > h.v0 && y < h.v1; })) continue;
        if (out.size() > row && fabsf(out.back().u1 - u[i]) < .003f) out.back().u1 = u[i + 1];
        else out.push_back({u[i], v[j], u[i + 1], v[j + 1]});
      }
      for (size_t i = row; i < out.size(); i++)
        for (size_t l = 0; l < row; l++)
          if (fabsf(out[l].v1 - out[i].v0) < .003f && fabsf(out[l].u0 - out[i].u0) < .003f && fabsf(out[l].u1 - out[i].u1) < .003f) {
            out[l].v1 = out[i].v1;
            out.erase(out.begin() + (long)i--);
            break;
          }
    }
    return out;
  }

  // ---- surfaces
  struct Band {
    float y0, y1;  // above the floor
    Finish f;
  };
  static Finish tile(MetroStyle::Skin q, float wear) { return S(q.col, M_TILE, wear, 0, q.lay / 8.f); }
  static Finish plain(unsigned c, float r = .9f) { return S(c, M_STONE, r, 0, 1); }
  const MetroStyle *styleOf(const Space &q) const {
    const int st = q.stop;
    return st >= 0 ? &metroStyle(metro::stopDefs()[st].look) : nullptr;
  }
  // The station a flight of stairs from the street belongs to.
  static int stopOf(const metro::WayDef &w) {
    for (size_t i = 0; i < metro::stopDefs().size(); i++)
      if (metro::stopDefs()[i].hub == w.hub && metro::stopDefs()[i].line == w.line) return (int)i;
    for (size_t i = 0; i < metro::stopDefs().size(); i++)
      if (metro::stopDefs()[i].hub == w.hub) return (int)i;
    return 0;
  }
  static bool isPublic(int kind) { return kind == metro::SP_PLATFORM || kind == metro::SP_MEZZ || kind == metro::SP_PASSAGE; }
  static constexpr float SKIRT = .12f, FRIEZE = .32f;
  static float friezeY(const Space &q) { return q.h - .22f - FRIEZE; }  // its lower edge above the floor
  std::vector<Band> bands(const Space &q) const {
    if (const MetroStyle *y = styleOf(q); y && isPublic(q.kind) && fine) {
      const float z = friezeY(q);
      return {{0, SKIRT, S(rgb(y->dado.col) * .55f, M_TILE, y->wear, 0, TL_PANEL / 8.f)}, {SKIRT, y->dadoH, tile(y->dado, y->wear)}, {y->dadoH, y->dadoH + .076f, S(y->trim, M_TILE, y->wear, 0, TL_BOND / 8.f)},
              {y->dadoH + .076f, z, tile(y->wall, y->wear)}, {z, z + FRIEZE, S(y->ground, M_TILE, y->wear, 0, TL_MOSAIC / 8.f)}, {z + FRIEZE, 9, tile(y->wall, y->wear)}};
    }
    if (const MetroStyle *y = styleOf(q); y && isPublic(q.kind)) return {{0, y->dadoH, tile(y->dado, y->wear)}, {y->dadoH, 9, tile(y->wall, y->wear)}};
    switch (q.kind) {
      case metro::SP_TUNNEL:
        if (const MetroStyle *y = styleOf(q); y && metro::lineDefs()[q.line].form == metro::TUBES) {  // the wall one looks at from an island platform
          const float d = metro::PLAT_H + .5f;
          return {{-1, d, plain(0x4a463f)}, {d, d + .7f, tile(y->dado, y->wear)}, {d + .7f, d + .78f, S(y->trim, M_TILE, y->wear, 0, TL_BOND / 8.f)}, {d + .78f, 9, tile(y->wall, y->wear)}};
        }
        [[fallthrough]];
      case metro::SP_YARD:
        return {{-1, .9f, plain(0x3c3935)}, {.9f, 1.12f, plain(0x6c675e)}, {1.12f, 9, plain(0x57524a)}};
      case metro::SP_GALLERY: return {{0, 1.1f, S(0x4d5a52, M_BRICK, .9f)}, {1.1f, 9, S(0x8f8a7e, M_BRICK, .9f)}};
      case metro::SP_PUMP: return {{0, 1.3f, plain(0x4c5b60)}, {1.3f, 9, plain(0x8d8f88)}};
      case metro::SP_POWER:
      case metro::SP_SIGNAL: return {{0, .15f, plain(0x3a3a3a)}, {.15f, 9, S(0xa6a596, M_BRICK, .9f)}};
      case metro::SP_STAFF: return {{0, 1.2f, S(0x5f7a66, M_TILE, .6f, 0, TL_SQUARE / 8.f)}, {1.2f, 9, plain(0xb7ae93)}};
      case metro::SP_CAMP: return {{0, 9, S(0x6c5a4c, M_BRICK, .95f)}};
      default: return {{-1, 9, plain(0x6a665d)}};
    }
  }
  Finish floorOf(const Space &q) const {
    if (const MetroStyle *y = styleOf(q); y && isPublic(q.kind)) return tile(y->floor, std::min(1.f, y->wear + .15f));
    switch (q.kind) {
      case metro::SP_TUNNEL:
      case metro::SP_YARD: return S(0x423d37, M_ROOF, .98f);
      case metro::SP_STAFF: return S(0x6a6256, M_TILE, .8f, 0, TL_QUARRY / 8.f);
      default: return S(0x6f6b62, M_TILE, .9f, 0, TL_TERRAZZO / 8.f);
    }
  }
  Finish roofOf(const Space &q) const {
    if (isPublic(q.kind)) return S(0xbdb6a4, M_STONE, .9f, 0, 1);
    return q.kind == metro::SP_TUNNEL ? plain(0x45413b) : plain(0x77736a);
  }
  static constexpr float BALLAST = .28f;  // its top below the rails
  float ground(const Space &q) const { return q.kind == metro::SP_TUNNEL || q.kind == metro::SP_YARD ? -BALLAST : 0; }

  // ---- stairs from the street: u metres down from the top step
  static constexpr int RISERS = metro::RISERS;
  static inline const float FLIGHT = metro::FLIGHT, LAND_0 = FLIGHT, LAND_1 = FLIGHT + metro::LANDING, FOOT = LAND_1 + FLIGHT, SLAB = -.35f;
  static float stairY(float u) {
    const float rise = CURB - metro::MEZZ_Y, mid = CURB - rise / 2;
    return u <= 0 ? CURB : u < LAND_0 ? lerp(CURB, mid, u / FLIGHT) : u < LAND_1 ? mid : u < FOOT ? lerp(mid, metro::MEZZ_Y, (u - LAND_1) / FLIGHT) : metro::MEZZ_Y;
  }
  static float shaftTop(float u) { return u < LAND_1 ? SLAB : SLAB + stairY(u) - stairY(LAND_1); }  // the sloping ceiling over the lower flight
  static float shaftEnd() { return LAND_1 + (SLAB - (metro::MEZZ_Y + metro::MEZZ_H)) / ((stairY(LAND_1) - metro::MEZZ_Y) / FLIGHT); }  // where it meets that of the hall

  // ---- any room
  void shell(const Space &q) {
    const float s0 = std::max(q.s0, a), s1 = std::min(q.s1, b), g = ground(q);
    if (s1 - s0 < .01f || metro::climbs(q.kind)) return;
    const auto skin = bands(q);
    std::vector<Rect> holes;
    auto paint = [&](const Rect &r, auto &&put) {
      for (const Band &z : skin) {
        const float v0 = std::max(r.v0, z.y0), v1 = std::min(r.v1, z.y1);
        if (v1 - v0 < .002f) continue;
        m.st = z.f;
        put(v0, v1);
      }
    };
    for (float to : {-1.f, 1.f}) {  // the walls beside one
      const float o = to > 0 ? q.o1 : q.o0;
      holes.clear();
      for (const Space *p : all)
        if (p != &q && !metro::climbs(p->kind) && (to > 0 ? p->o0 <= o + .02f && p->o1 > o + .05f : p->o1 >= o - .02f && p->o0 < o - .05f)) {
          const float s = clampf((p->s0 + p->s1) / 2, q.s0, q.s1);
          holes.push_back({p->s0, p->floor(s) - q.floor(s) + ground(*p), p->s1, p->floor(s) - q.floor(s) + p->h});
        }
      if (isPublic(q.kind)) meets(q, s0, s1, o, holes);
      for (const Rect &r : carve({s0, g, s1, q.h}, holes)) {
        paint(r, [&](float v0, float v1) { side(o, -to, r.u0, r.u1, q.floor(r.u0) + v0, q.floor(r.u0) + v1, q.floor(r.u1) + v0, q.floor(r.u1) + v1); });
        block(r.u0, r.u1, to > 0 ? o : o - .25f, to > 0 ? o + .25f : o, q.floor(r.u0) + r.v0, q.floor(r.u0) + r.v1);
      }
    }
    for (float to : {-1.f, 1.f}) {  // the walls at its ends
      const float s = to > 0 ? q.s1 : q.s0;
      if (to > 0 ? s <= a || s > b : s < a || s >= b) continue;
      holes.clear();
      for (const Space *p : all)
        if (p != &q && !metro::climbs(p->kind) && (to > 0 ? p->s0 <= s + .02f && p->s1 > s + .05f : p->s1 >= s - .02f && p->s0 < s - .05f))
          holes.push_back({p->o0, p->floor(s) - q.floor(s) + ground(*p), p->o1, p->floor(s) - q.floor(s) + p->h});
      if (q.kind == metro::SP_PASSAGE && other(q, s, q.o0 + .05f) && other(q, s, q.o1 - .05f)) continue;  // it ends in a room of another line
      for (const Rect &r : carve({q.o0, g, q.o1, q.h}, holes)) {
        paint(r, [&](float v0, float v1) { across(s, -to, r.u0, r.u1, q.floor(s) + v0, q.floor(s) + v1); });
        block(to > 0 ? s : s - .25f, to > 0 ? s + .25f : s, r.u0, r.u1, q.floor(s) + r.v0, q.floor(s) + r.v1);
      }
    }
    // Floor and ceiling, open where stairs go through.
    std::vector<Rect> below, above;
    if (q.kind == metro::SP_PLATFORM)
      for (const Space *p : all)  // a cabin on the platform brings its own floor
        if (p->kind == metro::SP_STAFF && p->o0 > q.o0 && p->o1 < q.o1 && p->s0 > q.s0 && p->s1 < q.s1) below.push_back({p->s0, p->o0, p->s1, p->o1});
    const float seam = behind(q);
    for (const Space *p : all) {
      if (!metro::climbs(p->kind) || p->o1 < q.o0 || p->o0 > q.o1 || p->s1 < q.s0 || p->s0 > q.s1) continue;
      const float lo = std::min(p->ya, p->yb), hi = std::max(p->ya, p->yb), f = q.floor((p->s0 + p->s1) / 2);
      if (p->kind == metro::SP_ENTRANCE) {
        const metro::WayDef &w = metro::wayDefs()[p->way];
        const float u0 = w.s + w.down * LAND_1, u1 = w.s + w.down * shaftEnd();
        if (hi > f + q.h && lo > f - .5f) above.push_back({std::min(u0, u1), p->o0, std::max(u0, u1), p->o1});
        continue;
      }
      if (lo < f - .5f && hi > f - .5f) below.push_back({p->s0, p->o0, p->s1, p->o1});
      if (hi > f + q.h + .1f && lo < f + q.h) above.push_back({p->s0, p->o0, p->s1, p->o1});
    }
    if (q.kind == metro::SP_YARD) below.push_back({metro::PIT_0, metro::YARD_TRACK[0] - metro::PIT_HW, metro::PIT_1, metro::YARD_TRACK[0] + metro::PIT_HW});
    const float deep = q.kind == metro::SP_PLATFORM ? 1.45f : .3f;
    for (const Rect &r : carve({s0, q.o0, s1, q.o1}, below)) {
      m.st = floorOf(q);
      level(1, r.u0, r.u1, r.v0, r.v1, q.floor(r.u0) + g - seam, q.floor(r.u1) + g - seam);
      if (q.ya == q.yb) block(r.u0, r.u1, r.v0, r.v1, q.ya + g - deep, q.ya + g, g < 0 ? SF_DIRT : SF_CONCRETE);
      else ramp(r.u0, r.u1, r.v0, r.v1, q.floor(r.u0) + g, q.floor(r.u1) + g, deep);
    }
    const MetroStyle *y = styleOf(q);
    const bool vault = y && y->roof == MR_VAULT && q.kind == metro::SP_MEZZ;
    if (vault) above.push_back({q.s0, -VAULT_HW, q.s1, VAULT_HW});
    for (const Rect &r : carve({s0, q.o0, s1, q.o1}, above)) {
      m.st = roofOf(q);
      level(-1, r.u0, r.u1, r.v0, r.v1, q.floor(r.u0) + q.h + seam, q.floor(r.u1) + q.h + seam);
      block(r.u0, r.u1, r.v0, r.v1, std::max(q.ya, q.yb) + q.h, std::max(q.ya, q.yb) + q.h + .2f);  // over a slope: high enough for who stands at its top
      if (fine && y && isPublic(q.kind)) ceiling(q, *y, r);
    }
    if (vault) barrel(q, *y, s0, s1);
    if (fine && y && isPublic(q.kind)) frieze(q, s0, s1);
  }
  // Whether a hall or passage of another line is there, at the same height.
  bool other(const Space &q, float s, float o) const {
    const vec3 p = at(s, o, q.ya + 1);
    for (const metro::Line &l : M.line) {
      float u, v;
      if (l.id == line || !M.locate(l.id, p.x, p.z, u, v)) continue;
      for (const Space &t : M.space)
        if (t.line == l.id && t.built && (t.kind == metro::SP_PASSAGE || t.kind == metro::SP_MEZZ) && fabsf(t.ya - q.ya) < .1f && t.holds(u, v)) return true;
    }
    return false;
  }
  // The gaps that such rooms leave in a wall along o.
  void meets(const Space &q, float s0, float s1, float o, std::vector<Rect> &holes) const {
    if (q.kind != metro::SP_PASSAGE) return;
    float from_ = -1;
    bool was = false;
    for (float s = s0; s <= s1 + .05f; s += .1f) {
      const bool in = s <= s1 && other(q, s, o);
      if (in && !was) from_ = s;
      if (!in && was && s - .1f > from_) holes.push_back({from_, -1, s - .1f, q.h + 1});
      was = in;
    }
  }
  static constexpr float VAULT_HW = 6.9f, VAULT_H = .95f, BAY = 4.5f;
  // The first multiple of `step` at or after s: things that repeat along a line do so without regard to pieces or rooms.
  static float from(float s, float step) { return ceilf(s / step - .001f) * step; }
  // Where passages of two lines run into each other, one lies a hair behind the other.
  float behind(const Space &q) const { return q.kind == metro::SP_PASSAGE && line == metro::LN_A ? .006f : 0; }
  // What hangs under a flat ceiling, all of it below the plane so that holes stay clean.
  void ceiling(const Space &q, const MetroStyle &y, const Rect &r) {
    const float top = q.ya + q.h + behind(q);
    if (y.roof == MR_BEAMS || y.roof == MR_VAULT) {
      for (float s = from(r.u0 + .15f, BAY); s < r.u1 - .15f; s += BAY) {
        m.st = y.roof == MR_BEAMS ? S(y.steel, M_METAL, .6f) : S(0xb5ac98, M_STONE, .9f, 0, 1);
        bar(s - .05f, s + .05f, r.v0, r.v1, top - .2f, top, ABOVE);
        if (y.roof == MR_BEAMS) bar(s - .13f, s + .13f, r.v0, r.v1, top - .225f, top - .2f);
      }
    } else if (y.roof == MR_JACK) {
      const float step = BAY / 3;
      for (float s = from(r.u0 - step, step); s < r.u1; s += step) {  // a low arch of plastered brick from beam to beam
        const float c0 = std::max(s + .07f, r.u0), c1 = std::min(s + step - .07f, r.u1);
        auto h = [&](float x) { const float t = (x - s) / step * 2 - 1; return top - .012f - .15f * t * t; };
        if (c1 - c0 > .05f) {
          const int n = 4;
          m.st = S(0xb0a68e, M_STONE, .95f, 0, 1);
          for (int i = 0; i < n; i++) {
            const float x0 = lerp(c0, c1, (float)i / n), x1 = lerp(c0, c1, (float)(i + 1) / n);
            level(-1, x0, x1, r.v0, r.v1, h(x0), h(x1));
            for (float e : {-1.f, 1.f}) side(e < 0 ? r.v0 : r.v1, e, x0, x1, h(x0), top, h(x1), top);
          }
          if (c0 == r.u0) across(c0, -1, r.v0, r.v1, h(c0), top);
          if (c1 == r.u1) across(c1, 1, r.v0, r.v1, h(c1), top);
        }
        if (s - .07f < r.u0 || s + .07f > r.u1) continue;
        m.st = S(y.steel, M_METAL, .65f);
        bar(s - .07f, s + .07f, r.v0, r.v1, top - .2f, top, ABOVE);
      }
    } else {  // coffers
      m.st = S(0xc4bca6, M_STONE, .9f, 0, 1);
      for (float s = from(r.u0 + .2f, 1.5f); s < r.u1 - .2f; s += 1.5f) bar(s - .14f, s + .14f, r.v0, r.v1, top - .16f, top, ABOVE);
      for (float o = from(r.v0 + .2f, 1.5f); o < r.v1 - .2f; o += 1.5f) bar(r.u0, r.u1, o - .14f, o + .14f, top - .155f, top, ABOVE);
    }
  }
  static float vaultY(float o) { return VAULT_H * sqrtf(std::max(0.f, 1 - o * o / (VAULT_HW * VAULT_HW))); }
  // A flat barrel vault over the middle of a hall, with ribs on the columns.
  void barrel(const Space &q, const MetroStyle &y, float s0, float s1) {
    const float top = q.ya + q.h;
    const int n = fine ? 14 : 6;
    auto o = [&](int i) { return -VAULT_HW * cosf(PI * i / n); };
    for (int i = 0; i < n; i++) {
      const float o0 = o(i), o1 = o(i + 1), y0 = top + vaultY(o0), y1 = top + vaultY(o1);
      auto strip = [&](float a0, float a1, float in) {  // across the line, so level() does not fit
        const vec3 p = at(a0, o0, y0 - in), r = at(a1, o0, y0 - in), t = at(a1, o1, y1 - in), w = at(a0, o1, y1 - in);
        const float L = PI * VAULT_HW * .55f;
        face(p, r, t, w, {a0, L * i / n}, {a1, L * i / n}, {a1, L * (i + 1) / n}, {a0, L * (i + 1) / n}, {0, -1, 0});
      };
      m.st = tile({y.wall.col, TL_BOND}, y.wear * .6f);
      for (float c0 = s0; c0 < s1 - .01f; c0 += 24) strip(c0, std::min(c0 + 24, s1), 0);
      if (!fine) continue;
      for (float s = from(s0 + .2f, BAY); s < s1 - .2f; s += BAY) {
        m.st = S(y.ground, M_TILE, y.wear, 0, TL_MOSAIC / 8.f);
        strip(s - .16f, s + .16f, .07f);
        for (float e : {-1.f, 1.f}) face(at(s + e * .16f, o0, y0), at(s + e * .16f, o1, y1), at(s + e * .16f, o1, y1 - .07f), at(s + e * .16f, o0, y0 - .07f), {o0, 0}, {o1, 0}, {o1, .07f}, {o0, .07f}, M.frame(line, s).d * e);
      }
    }
    for (float to : {-1.f, 1.f})
      if (const float s = to > 0 ? q.s1 : q.s0; to > 0 ? s > a && s <= b : s >= a && s < b) {
        m.st = tile(y.wall, y.wear);
        for (int i = 0; i < n; i++) face(at(s, o(i), top), at(s, o(i + 1), top), at(s, o(i + 1), top + vaultY(o(i + 1))), at(s, o(i), top + vaultY(o(i))), {o(i), top}, {o(i + 1), top}, {o(i + 1), top + vaultY(o(i + 1))}, {o(i), top + vaultY(o(i))}, M.frame(line, s).d * -to);
      }
    if (!fine) return;
    m.st = S(y.trim, M_TILE, y.wear, 0, TL_BOND / 8.f);  // the moulding it springs from
    for (float e : {-1.f, 1.f}) bar(s0, s1, e > 0 ? VAULT_HW - .01f : -VAULT_HW - .11f, e > 0 ? VAULT_HW + .11f : -VAULT_HW + .01f, top - .1f, top + .02f, ABOVE | BACK | AHEAD);
    block(s0, s1, -VAULT_HW, VAULT_HW, top + VAULT_H, top + VAULT_H + .2f);
  }
  // A picture on a wall along the line, x from left to right as one sees it. o: the wall, to: the side one stands on.
  void picture(float o, float to, float s, float y, float w, float h, vec4 uv, float out = .012f, float emis = 0) {
    MB q = spot(s, o + to * out, y, to < 0);
    Kit::decal(q, {-w / 2, 0, 0}, {w, 0, 0}, {0, h, 0}, uv, emis);
  }
  void frieze(const Space &q, float s0, float s1) {
    if (q.stop < 0 || q.kind == metro::SP_PASSAGE) return;
    const vec4 uv = Kit::tMtStop[q.stop].frieze;
    const float w = FRIEZE * 4, y = q.ya + friezeY(q);
    if (uv.z == 0) return;
    for (float to : {-1.f, 1.f})
      if (q.kind != metro::SP_PLATFORM || (q.o0 > 0) == (to > 0))  // a platform has one wall
        for (float s = from(std::max(q.s0, s0 - w), w) + w / 2; s < q.s1 - w / 2; s += w)
          if (mine(s)) picture(to > 0 ? q.o1 : q.o0, -to, s, y, w, FRIEZE, uv, .006f);
  }

  // ---- pieces that stations share -----------------------------------------------------
  // A column from y0 to y1. The style says which kind.
  void column(float s, float o, float y0, float y1, const MetroStyle &y) {
    if (!mine(s)) return;
    const bool steel = y.column == MC_STEEL || y.column == MC_IRON;
    Wreckable one(*this, steel ? FIT_POST : FIT_COLUMN, steel ? y.steel : y.wall.col);
    MB q = spot(s, o, y0);
    const float h = y1 - y0;
    switch (y.column) {
      case MC_STEEL:
        q.st = S(y.steel, M_METAL, .5f);
        q.bbox({-.13f, 0, -.15f}, {.13f, h, -.125f}, 12);
        q.bbox({-.13f, 0, .125f}, {.13f, h, .15f}, 12);
        q.bbox({-.014f, 0, -.125f}, {.014f, h, .125f}, 12 | 48);
        q.bbox({-.2f, 0, -.2f}, {.2f, .03f, .2f}, 4);
        for (float u : {.5f, 1.1f, 1.7f, 2.3f, 2.9f})
          if (u < h - .2f)
            for (float e : {-.09f, .09f})
              for (float z : {-.153f, .153f}) q.box({e, u, z}, {.016f, .016f, .008f}, z < 0 ? 32 : 16);
        break;
      case MC_IRON:
        q.st = S(y.steel, M_METAL, .45f);
        Kit::lathe(q, {0, 0, 0}, {0, 1, 0}, {{.2f, 0}, {.2f, .1f}, {.2f, .1f}, {.15f, .16f}, {.13f, .22f}, {.13f, .22f}, {.105f, h - .55f}, {.105f, h - .55f}, {.15f, h - .5f}, {.11f, h - .44f}, {.14f, h - .3f}, {.25f, h - .08f}, {.25f, h - .08f}, {.27f, h - .08f}, {.27f, h - .08f}, {.27f, h}}, 12);
        break;
      case MC_TILED:
        q.st = tile(y.dado, y.wear);
        q.bbox({-.24f, 0, -.24f}, {.24f, 1.25f, .24f}, 12);
        q.st = tile(y.wall, y.wear);
        q.bbox({-.24f, 1.25f, -.24f}, {.24f, h - .3f, .24f}, 12);
        q.st = S(y.trim, M_TILE, y.wear, 0, TL_BOND / 8.f);
        q.bbox({-.27f, h - .3f, -.27f}, {.27f, h, .27f}, 8);
        break;
      case MC_ROUND: {
        auto ring = [&](float r, float v0, float v1, Finish f) {
          q.st = f;
          q.cyl({0, v0, 0}, {0, v1, 0}, r, r, 16, false);
        };
        ring(.27f, 0, .14f, S(y.trim, M_TILE, y.wear, 0, TL_BOND / 8.f));
        q.cyl({0, .14f, 0}, {0, .16f, 0}, .27f, .23f, 16, false);
        ring(.23f, .16f, 1.3f, S(y.dado.col, M_TILE, y.wear, 0, TL_MOSAIC / 8.f));
        ring(.24f, 1.3f, 1.42f, S(y.trim, M_TILE, y.wear, 0, TL_MOSAIC / 8.f));
        ring(.23f, 1.42f, h - .5f, S(y.wall.col, M_TILE, y.wear, 0, TL_MOSAIC / 8.f));
        q.st = S(y.trim, M_TILE, y.wear, 0, TL_MOSAIC / 8.f);
        Kit::lathe(q, {0, h - .5f, 0}, {0, 1, 0}, {{.23f, 0}, {.26f, .04f}, {.24f, .08f}, {.27f, .22f}, {.4f, .42f}, {.4f, .42f}, {.4f, .5f}}, 16);
        break;
      }
    }
    lump(q, {-.2f, 0, -.2f}, {.2f, h, .2f}, SF_METAL, true);
  }
  // A lamp under a ceiling at y: what it looks like, and its light. `along`: which way a long one runs.
  void lamp(float s, float o, float y, const MetroStyle &st, bool lit = true, float power = 1) {
    if (!mine(s)) return;
    Wreckable one(*this, FIT_LAMP, 0xd8d8d0);
    MB q = spot(s, o, y);
    float drop = .25f;
    switch (st.lamp) {
      case ML_TUBE:
        q.st = S(0x8c8e8c, M_METAL, .6f);
        q.bbox({-.66f, -.09f, -.07f}, {.66f, -.02f, .07f});
        for (float x : {-.5f, .5f}) q.bbox({x - .01f, -.02f, -.01f}, {x + .01f, .0f, .01f}, 12);
        q.st = S(st.light, M_GLOW, .4f, .75f);
        for (float z : {-.04f, .04f}) q.cyl({-.6f, -.115f, z}, {.6f, -.115f, z}, .02f, .02f, 6);
        break;
      case ML_GLOBE:
        drop = .6f;
        q.st = S(0x6a5a34, M_METAL, .4f, 0, .7f);
        q.cyl({0, -.36f, 0}, {0, 0, 0}, .014f, .014f, 6, false);
        q.cyl({0, -.03f, 0}, {0, 0, 0}, .07f, .09f, 10);
        q.cyl({0, -.42f, 0}, {0, -.34f, 0}, .085f, .03f, 10);
        q.st = S(st.light, M_GLOW, .4f, .32f);
        q.ball({0, -.56f, 0}, {.17f, .17f, .17f}, 14, 9);
        break;
      case ML_BULB:
        q.st = S(0x3a3a38, M_METAL, .6f);
        q.cyl({0, -.12f, 0}, {0, 0, 0}, .05f, .07f, 8);
        q.cyl({0, -.17f, 0}, {0, -.12f, 0}, .2f, .05f, 12, false);
        for (int i = 0; i < 6; i++) {
          const float t = TAU * i / 6;
          q.cyl({cosf(t) * .1f, -.16f, sinf(t) * .1f}, {cosf(t) * .07f, -.34f, sinf(t) * .07f}, .005f, .005f, 4, false);
        }
        q.st = S(st.light, M_GLOW, .4f, .8f);
        q.ball({0, -.23f, 0}, {.06f, .08f, .06f}, 10, 7);
        drop = .3f;
        break;
      case ML_TROUGH:
        q.st = S(st.trim, M_METAL, .5f, 0, .3f);
        q.bbox({-BAY / 2, -.16f, -.17f}, {BAY / 2, 0, -.15f});
        q.bbox({-BAY / 2, -.16f, .15f}, {BAY / 2, 0, .17f});
        q.st = S(st.light, M_GLOW, .5f, .28f);
        q.bbox({-BAY / 2, -.13f, -.15f}, {BAY / 2, -.11f, .15f}, 8 | 48);
        break;
    }
    if (lit) light(s, o, y - drop - .15f, st.light * (1.55f * power), st.lamp == ML_BULB ? 9.5f : 11.f);
  }
  // Stairs with real steps, from (s0, y0) to (s1, y1), closed to the floor below; `base` is that floor.
  void steps(float s0, float s1, float o0, float o1, float y0, float y1, float base, Finish tread, Finish flank, unsigned nose, bool open = true) {
    if (y0 > y1) std::swap(s0, s1), std::swap(y0, y1);  // from the foot up
    const float d = s1 > s0 ? 1.f : -1.f, L = fabsf(s1 - s0), H = y1 - y0;
    const int n = std::max(1, (int)roundf(H / metro::STEP));
    if (!fine) {
      m.st = tread;
      level(1, std::min(s0, s1), std::max(s0, s1), o0, o1, s0 < s1 ? y0 : y1, s0 < s1 ? y1 : y0);
      return;
    }
    for (int i = 0; i < n; i++) {
      const float u0 = s0 + d * L * i / n, u1 = s0 + d * L * (i + 1) / n, h0 = y0 + H * i / n, h1 = y0 + H * (i + 1) / n;
      m.st = tread;
      across(u0, -d, o0, o1, h0, h1);
      level(1, std::min(u0, u1), std::max(u0, u1), o0, o1, h1, h1);
      m.st = S(nose, M_PAINT, .6f);
      level(1, std::min(u0, u0 + d * .04f), std::max(u0, u0 + d * .04f), o0 + .05f, o1 - .05f, h1 + .005f, h1 + .005f);
      if (!open || h1 <= base + .01f) continue;
      m.st = flank;
      for (float e : {-1.f, 1.f}) side(e < 0 ? o0 : o1, e, std::min(u0, u1), std::max(u0, u1), base, h1);
    }
    ramp(s0, s1, o0, o1, y0, y1, open ? std::max(.3f, y0 - base) : 1.f);
  }
  // A railing between two points at the height of the floor, in the manner of the station.
  void railing(float s0, float o0, float y0, float s1, float o1, float y1, const MetroStyle &y, float h = 1.02f, bool solid = true) {
    const vec3 p = at(s0, o0, y0), q = at(s1, o1, y1), e = q - p, up{0, 1, 0};
    const float L = len(flat(e));
    if (L < .05f) return;
    m.st = S(y.steel, M_METAL, .45f);
    m.cyl(p + up * h, q + up * h, .028f, .028f, 7);
    m.cyl(p + up * .12f, q + up * .12f, .017f, .017f, 5, false);
    const int posts = std::max(1, (int)ceilf(L / 1.6f)), bars = std::max(1, (int)(L / .16f));
    for (int i = 0; i <= posts; i++) m.cyl(lerp(p, q, (float)i / posts), lerp(p, q, (float)i / posts) + up * h, .024f, .024f, 6, false);
    for (int i = 1; i < bars; i++) m.cyl(lerp(p, q, (float)i / bars) + up * .12f, lerp(p, q, (float)i / bars) + up * h, .009f, .009f, 4, false);
    if (!solid) return;
    k.rail({p + up * (h + .028f), q + up * (h + .028f)}, SF_METAL, "Station Railing");
    const vec3 c = (p + q) * .5f;
    if (fabsf(e.y) < .05f) k.solid(SOL_BOX, c, {L / 2, 0, .04f}, atan2f(e.z, e.x), y0, y0 + h, y0 + h, SF_METAL, true);
    else k.slope(p, q, .04f, .05f, h, SF_METAL, true);
  }
  // The fence between the free and the paid part, standing at o along the line, in bays of about 3 m.
  void fence(float s0, float s1, float o, float y, const MetroStyle &st) {
    const int n = std::max(1, (int)roundf((s1 - s0) / 3));
    for (int i = 0; i < n && s1 - s0 > .1f; i++) fenceBay(lerp(s0, s1, (float)i / n), lerp(s0, s1, (float)(i + 1) / n), o, y, st);
  }
  void fenceBay(float s0, float s1, float o, float y, const MetroStyle &st) {
    Wreckable one(*this, FIT_FENCE, st.fence == MF_HALF ? st.dado.col : st.steel);
    s0 += .005f, s1 -= .005f;  // clear of the next one and of the wall at the end
    const float L = s1 - s0;
    if (st.fence == MF_HALF) {
      m.st = tile(st.dado, st.wear);
      bar(s0, s1, o - .1f, o + .1f, y, y + .82f, BELOW | ABOVE);
      m.st = S(st.trim, M_STONE, .6f, 0, 1);
      bar(s0, s1, o - .13f, o + .13f, y + .82f, y + .88f);
      m.st = S(0xc49a4a, M_METAL, .35f, 0, .4f);
      bar(s0, s1, o - .02f, o + .02f, y + 1.1f, y + 1.14f);
      for (float s = s0 + .1f; s < s1; s += 1.1f) bar(s, s + .03f, o - .015f, o + .015f, y + .88f, y + 1.1f, BELOW | ABOVE);
      block(s0, s1, o - .1f, o + .1f, y, y + 1.14f, SF_METAL, true);
      return;
    }
    const float h = st.fence == MF_MESH ? 2.35f : 1.9f;
    m.st = S(st.steel, M_METAL, .45f);
    const int n = std::max(1, (int)ceilf(L / 1.5f));
    for (int i = 0; i <= n; i++) {
      const float s = lerp(s0 + .03f, s1 - .03f, (float)i / n);
      const vec3 p = at(s, o, y);
      m.cyl(p, p + vec3{0, h, 0}, .036f, .036f, 7);
    }
    for (float v : {.1f, h - .12f}) bar(s0, s1, o - .03f, o + .03f, y + v, y + v + .05f, BACK | AHEAD);
    if (st.fence == MF_MESH) {
      m.st = S(0x8a8e90, M_FENCE, .5f);
      side(o, 1, s0, s1, y + .15f, y + h - .12f);
    } else
      for (int i = 0; i < n; i++) {
        const int bars = std::max(2, (int)(L / n / .14f));
        for (int j = 1; j < bars; j++) {
          const float s = lerp(s0 + .03f, s1 - .03f, (i + (float)j / bars) / n);
          bar(s - .009f, s + .009f, o - .009f, o + .009f, y + .15f, y + h - .12f, BELOW | ABOVE);
        }
      }
    block(s0, s1, o - .04f, o + .04f, y, y + h, SF_METAL, true);
  }
  // Four turnstiles and a gate for prams in a gap of the fence. They turn for everybody: who has not paid is the business of ft_metro.inl.
  void turnstiles(float s0, int n, float o, float y, float in, const MetroStyle &st) {  // in: the side (sign of o) where the paid part lies
    for (int i = 0; i <= n; i++) {
      Wreckable one(*this, FIT_GATE, 0xa2a7a6);
      MB q = spot(s0 + i * metro::GATE_W, o, y, in < 0);
      q.st = S(0xa2a7a6, M_PLAIN, .32f);
      q.bbox({-.1f, 0, -.55f}, {.1f, .98f, .55f}, 4);
      q.st = S(0x2a2c2e, M_METAL, .4f);
      q.bbox({-.11f, .98f, -.56f}, {.11f, 1.02f, .56f});
      q.st = S(0x50e070, M_GLOW, .4f, .3f);
      q.bbox({-.05f, .8f, -.557f}, {.05f, .86f, -.55f}, 32);
      lump(q, {-.1f, 0, -.55f}, {.1f, 1.02f, .55f});
      if (i == n) break;
      q.st = S(0xd4d8d6, M_METAL, .3f, 0, .35f);
      const vec3 hub{.1f, .86f, .1f};
      for (int j = 0; j < 3; j++) {  // three arms on a hub, one of them across
        const float t = TAU * j / 3;
        q.cyl(hub, hub + vec3{j ? .2f : .58f, j ? -.42f * cosf(t) * -1.f - .3f : 0.f, j ? .34f * sinf(t) : 0.f}, .018f, .018f, 7);
      }
    }
    if (!fine) return;
    Wreckable over(*this, FIT_SIGN, 0x141414);
    const float mid = s0 + n * metro::GATE_W / 2;
    for (float e : {-1.f, 1.f}) {
      MB q = spot(mid, o, y + 2.22f, e < 0);
      q.st = S(0x141414, M_METAL, .5f);
      if (e > 0) q.bbox({-.9f, -.02f, -.04f}, {.9f, .38f, .04f});
      Kit::decal(q, {-.88f, 0, .048f}, {1.76f, 0, 0}, {0, .352f, 0}, e == in ? Kit::tMtWayOut : Kit::tMtFare, .12f);
    }
    m.st = S(st.steel, M_METAL, .5f);
    for (float s : {mid - .8f, mid + .8f}) bar(s - .015f, s + .015f, o - .015f, o + .015f, y + 2.6f, y + metro::MEZZ_H, BELOW | ABOVE);
  }
  // The clerk behind glass, against a wall at o.
  void booth(float s, float o, float y, float to, const MetroStyle &st) {
    Wreckable one(*this, FIT_BOOTH, st.dado.col);
    MB q = spot(s, o, y, to < 0), g(&k.glass);
    g.X = q.X;
    const float W = 1.5f, D = 1.9f, H = 2.5f;
    q.st = tile(st.dado, st.wear);
    q.bbox({-W, 0, 0}, {W, 1.02f, D}, 4 | 16);
    q.st = S(st.trim, M_METAL, .4f, 0, .4f);
    q.bbox({-W - .04f, 1.02f, 0}, {W + .04f, 1.08f, D + .1f}, 16);
    q.st = S(st.steel, M_METAL, .5f);
    for (float x : {-W, -.5f, .5f, W}) q.bbox({x - .03f, 1.08f, D - .06f}, {x + .03f, H - .3f, D}, 12);
    q.bbox({-W - .06f, H - .3f, 0}, {W + .06f, H, D + .08f}, 16);
    g.st = S(0x9ab0a8, M_PANE, .1f, 0, .12f);
    g.quad({-W, 1.08f, D - .03f}, {W, 1.08f, D - .03f}, {W, H - .3f, D - .03f}, {-W, H - .3f, D - .03f});
    for (float x : {-W, W}) g.quad({x, 1.08f, 0}, {x, 1.08f, D - .03f}, {x, H - .3f, D - .03f}, {x, H - .3f, 0});
    Kit::decal(q, {-1.35f, H - .28f, D + .09f}, {2.7f, 0, 0}, {0, .26f, 0}, Kit::tMtToken, .25f);
    Kit::decal(q, {-.4f, .25f, D + .006f}, {.8f, 0, 0}, {0, .6f, 0}, Kit::tMtFare);
    q.st = S(0x5c4630, M_WOOD, .7f);  // inside: a counter, a stool, a till, a rack of maps
    q.bbox({-W + .05f, .98f, 1.2f}, {W - .05f, 1.03f, D - .08f});
    q.st = S(0x2c3034, M_PLAIN, .5f);
    q.bbox({-.95f, 1.03f, 1.35f}, {-.55f, 1.3f, 1.65f}, 4);
    q.cyl({.1f, .0f, .8f}, {.1f, .62f, .8f}, .03f, .03f, 6, false);
    q.cyl({.1f, .62f, .8f}, {.1f, .7f, .8f}, .2f, .2f, 12);
    Kit::decal(q, {.5f, 1.3f, .02f}, {.55f, 0, 0}, {0, .9f, 0}, metroMaps.net);
    q.st = S(0xfff0d0, M_GLOW, .4f, .4f);
    q.bbox({-.6f, H - .36f, .8f}, {.6f, H - .31f, 1.0f}, 8);
    lump(q, {-W, 0, 0}, {W, H, D}, SF_METAL, false);
    light(s, o + to * 1.1f, y + 2.f, vec3{1.f, .85f, .6f} * .9f, 4.5f);
  }
  // ---- what comes along a wall, a bay each: see MetroStyle. `o` the wall, `to` the side of the room
  static void ring(MB &q, vec3 c, float in, float out) {  // flat on a wall
    for (int i = 0; i < 24; i++) {
      const float u = TAU * i / 24, v = TAU * (i + 1) / 24;
      const vec3 a{cosf(u), sinf(u), 0}, b{cosf(v), sinf(v), 0};
      q.quadFacing(c + a * in, c + a * out, c + b * out, c + b * in, {0, 0, 1});
    }
  }
  // The maps, with a pin where one is: see core/metro_diagram.inl. lo: lower left corner on the wall, w: how wide
  void netMap(MB &q, vec3 lo, float w, int stop) {
    const float h = w * MetroMaps::H / MetroMaps::W;
    Kit::decal(q, lo, {w, 0, 0}, {0, h, 0}, metroMaps.net, .07f);
    if (stop < 0) return;
    const vec2 p = metroOnMap(stop);
    const vec3 c = lo + vec3{p.x * w, p.y * h, .005f};
    q.st = S(0xc81e1a, M_PLAIN, .4f);
    ring(q, c, w * .019f, w * .028f);
    const float side = metro::stopDefs()[stop].line == metro::LN_B ? 0 : metro::stopDefs()[stop].line == metro::LN_C ? -1.f : 1.f;  // where no name is
    const float tw = w * .22f, x = side > 0 ? c.x + w * .036f : side < 0 ? c.x - w * .036f - tw : clampf(c.x - tw / 2, lo.x + .02f * w, lo.x + w * .76f);
    Kit::decal(q, {x, c.y + (side == 0 ? w * .036f : -tw / 8), c.z}, {tw, 0, 0}, {0, tw / 4, 0}, Kit::tMtHere, .1f);
  }
  void lineMap(MB &q, vec3 lo, float w, int stop) {
    const int l = stop < 0 ? line : metro::stopDefs()[stop].line;
    if (metroMaps.strip[l].z == 0) return;
    const float h = w * MetroMaps::SH / MetroMaps::SW, u = stop < 0 ? -1 : metroOnStrip(stop);
    Kit::decal(q, lo, {w, 0, 0}, {0, h, 0}, metroMaps.strip[l], .10f);
    if (u < 0) return;
    q.st = S(0xc81e1a, M_PLAIN, .4f);
    ring(q, {lo.x + u * w, lo.y + h * 119 / MetroMaps::SH, lo.z + .005f}, h * .115f, h * .165f);
  }
  void bay(char c, float s, float o, float to, float y, int stop, const MetroStyle &st, const MetroArt &art, Rng &r) {
    if (c == 'J') {  // two machines: break one and the other still sells
      for (int i = 0; i < 2; i++) {
        Wreckable one(*this, FIT_MACHINE, i ? 0x24282e : 0xb01c1c);
        MB q = spot(s + (i ? .56f : -.56f), o, y, to < 0);
        q.st = S(i ? 0x2c3036 : 0x9a1a1a, M_METAL, .4f);
        q.bbox({-.5f, .05f, 0}, {.5f, 1.86f, .62f}, 16);
        q.st = S(0x141416, M_METAL, .6f);
        q.bbox({-.46f, 0, .04f}, {.46f, .05f, .58f}, 4 | 8);
        Kit::decal(q, {-.46f, .1f, .628f}, {.92f, 0, 0}, {0, 1.7f, 0}, i ? Kit::tMtSnack : Kit::tMtCola, .32f);
        lump(q, {-.5f, 0, 0}, {.5f, 1.86f, .62f}, SF_METAL, false);
      }
      light(s, o + to * 1.1f, y + 1.3f, vec3{1.f, .75f, .68f} * .55f, 3.2f);
      return;
    }
    if (c == 'Y') {  // fare cards
      for (int i = 0; i < 2; i++) {
        Wreckable one(*this, FIT_MACHINE, 0xb9bec0);
        MB q = spot(s + (i ? .58f : -.58f), o, y, to < 0);
        q.st = S(0xa9aeb0, M_METAL, .35f, 0, .4f);
        q.bbox({-.5f, 0, 0}, {.5f, 1.72f, .5f}, 16 | 4);
        q.st = S(0xe0a21a, M_METAL, .4f);
        q.bbox({-.52f, 1.72f, 0}, {.52f, 1.82f, .54f}, 16);
        Kit::decal(q, {-.47f, .18f, .508f}, {.94f, 0, 0}, {0, 1.5f, 0}, Kit::tMtVend, .22f);
        lump(q, {-.5f, 0, 0}, {.5f, 1.82f, .52f}, SF_METAL, false);
      }
      return;
    }
    Wreckable one(*this, c == 'B' ? FIT_BENCH : c == 'L' ? FIT_STAND : c == 'K' || c == 'D' ? FIT_BOOTH : FIT_SIGN, c == 'B' ? 0x8a5a30 : 0x8c8e8e);
    one.keep = c == 'T' || c == 'O' || c == 'P' || c == 'G';  // mosaic and paper: part of the wall
    MB q = spot(s, o, y, to < 0);
    auto frame = [&](float x, float v, float w, float h, unsigned col) {  // a shallow case round a picture
      q.st = S(col, M_METAL, .4f, 0, .6f);
      q.bbox({x - w / 2 - .06f, v - .06f, 0}, {x + w / 2 + .06f, v, .05f}, 16);
      q.bbox({x - w / 2 - .06f, v + h, 0}, {x + w / 2 + .06f, v + h + .06f, .05f}, 16);
      q.bbox({x - w / 2 - .06f, v, 0}, {x - w / 2, v + h, .05f}, 16 | 12);
      q.bbox({x + w / 2, v, 0}, {x + w / 2 + .06f, v + h, .05f}, 16 | 12);
    };
    switch (c) {
      case 'T': Kit::decal(q, {-1.5f, 1.48f, .012f}, {3, 0, 0}, {0, .94f, 0}, art.tablet); break;
      case 'O': Kit::decal(q, {-.5f, 1.44f, .012f}, {1, 0, 0}, {0, 1, 0}, art.badge); break;
      case 'A':
        frame(0, 1.15f, 2.3f, 1.12f, 0x8c8e8e);
        Kit::decal(q, {-1.15f, 1.15f, .012f}, {2.3f, 0, 0}, {0, 1.12f, 0}, Kit::tAds[r.i(8)], .05f);
        break;
      case 'S':
        for (float x : {-1.05f, 1.05f}) {
          const int i = r.i((int)Kit::tShow.size());
          frame(x, 1.5f, 1.7f, .52f, 0x8a6a2a);
          Kit::decal(q, {x - .85f, 1.5f, .012f}, {1.7f, 0, 0}, {0, .52f, 0}, Kit::tShow[i], .06f);
          if (st.frieze == MZ_BULBS) {
            q.st = S(st.light, M_GLOW, .4f, .5f);
            for (int j = 0; j < 9; j++) q.ball({x - .88f + j * .22f, 2.09f, .05f}, {.03f, .03f, .03f}, 6, 4);
          }
        }
        break;
      case 'P':
        for (float x : {-.85f, 0.f, .85f}) Kit::decal(q, {x - .3f + r.r(-.05f, .05f), 1.3f + r.r(-.04f, .1f), .008f + .004f * (x > 0)}, {.6f, r.r(-.02f, .02f), 0}, {0, .83f, 0}, Kit::tPosters[r.i(12)]);
        break;
      case 'M':
        frame(0, .55f, 1.2f, 1.92f, 0x8c8e8e);
        netMap(q, {-.6f, .55f, .012f}, 1.2f, stop);
        break;
      case 'Z':  // the line this is, with all its stops
        frame(0, 1.55f, 4.0f, .5f, 0x2a2c2e);
        lineMap(q, {-2.f, 1.55f, .012f}, 4.f, stop);
        break;
      case 'E':  // hose and extinguisher
        q.st = S(0x8a1a16, M_METAL, .45f);
        q.bbox({-.42f, .85f, 0}, {.28f, 1.75f, .16f}, 16);
        Kit::decal(q, {-.4f, .87f, .168f}, {.66f, 0, 0}, {0, .86f, 0}, Kit::tMtHose, .03f);
        q.st = S(0xc01e18, M_METAL, .3f);
        q.cyl({.55f, .8f, .12f}, {.55f, 1.22f, .12f}, .075f, .075f, 12);
        q.cyl({.55f, 1.22f, .12f}, {.55f, 1.28f, .12f}, .075f, .02f, 12, false);
        q.st = S(0x1a1a1c, M_RUBBER, .6f);
        q.cyl({.55f, 1.27f, .12f}, {.55f, 1.36f, .12f}, .02f, .02f, 6);
        q.cyl({.57f, 1.32f, .14f}, {.63f, .95f, .17f}, .012f, .012f, 5);
        break;
      case 'B': {
        q.st = S(0x8a5a30, M_WOOD, .5f);
        q.bbox({-1.3f, .42f, .08f}, {1.3f, .47f, .52f});
        q.bbox({-1.3f, .58f, .05f}, {1.3f, .86f, .09f});
        q.st = S(st.steel, M_METAL, .5f);
        for (float x : {-1.3f, -.44f, .44f, 1.3f}) {
          q.bbox({x - .025f, 0, .08f}, {x + .025f, .42f, .5f}, 12);
          q.bbox({x - .025f, .47f, .1f}, {x + .025f, .68f, .5f}, 4);
        }
        lump(q, {-1.3f, 0, .05f}, {1.3f, .47f, .52f}, SF_WOOD);
        for (float e : {.08f, .52f}) k.rail({xform(q.X, {-1.3f, .48f, e}), xform(q.X, {1.3f, .48f, e})}, SF_WOOD, "Platform Bench");
        break;
      }
      case 'C': {
        const vec3 p = xform(q.X, {0, 0, .42f});
        k.prop(PR_PHONE, p, yaw(s) + (to < 0 ? -PI / 2 : PI / 2));
        k.prop(PR_TRASH, xform(q.X, {1.1f, 0, .45f}));
        break;
      }
      case 'D':
        q.st = S(blend(st.steel, 0x707070, .4f), M_METAL, .5f);
        q.bbox({-.48f, 0, 0}, {.48f, 2.1f, .04f}, 16 | 4);
        q.st = S(st.trim, M_METAL, .5f, 0, .3f);
        for (float x : {-.54f, .48f}) q.bbox({x, 0, 0}, {x + .06f, 2.16f, .07f}, 16 | 4);
        q.bbox({-.48f, 2.1f, 0}, {.48f, 2.16f, .07f}, 16);
        q.st = S(0xc8ccce, M_METAL, .25f, 0, .9f);
        q.ball({.36f, 1.02f, .08f}, {.035f, .035f, .035f}, 8, 6);
        Kit::decal(q, {-.3f, 1.45f, .046f}, {.6f, 0, 0}, {0, .225f, 0}, Kit::tMtStaff);
        break;
      case 'X':
        frame(0, 1.18f, 2.2f, 1.1f, 0x5a4630);
        Kit::decal(q, {-1.1f, 1.18f, .012f}, {2.2f, 0, 0}, {0, 1.1f, 0}, Kit::tMtOld[r.i(4)]);
        break;
      case 'K':  // the way up to the street until 1948: an arch full of rough brick, with boards across it
        q.st = S(0x7a4a38, M_BRICK, .95f);
        q.bbox({-1.25f, 0, 0}, {1.25f, 2.25f, .07f}, 16 | 4);
        q.st = S(st.trim, M_TILE, 1.f, 0, TL_BOND / 8.f);
        for (float x : {-1.45f, 1.25f}) q.bbox({x, 0, 0}, {x + .2f, 2.25f, .12f}, 16 | 4);
        q.bbox({-1.45f, 2.25f, 0}, {1.45f, 2.47f, .12f}, 16);
        q.st = S(0x6b4f34, M_WOOD, .95f);
        for (int i = 0; i < 4; i++) {
          MB t = q;
          t.X = q.X * mTrans({r.r(-.06f, .06f), .45f + i * .5f, .09f + .004f * i}) * mQuat(qaxis({0, 0, 1}, r.r(-.09f, .09f)));
          t.bbox({-1.2f, -.09f, 0}, {1.2f, .09f, .03f});
        }
        break;
      case 'L': {  // planks against the wall, a heap of fallen tiles and plaster before it
        for (int i = 0; i < 4; i++) {
          MB t = q;
          t.X = q.X * mTrans({-1.0f + i * .31f, 0, .5f + .05f * i}) * mQuat(qaxis({1, 0, 0}, -.19f - .012f * i));
          t.st = S(i & 1 ? 0x6b5236 : 0x59452f, M_WOOD, .95f);
          t.bbox({-.13f, 0, -.02f}, {.13f, 2.1f + .15f * (i % 3), .02f});
        }
        for (int i = 0; i < 46; i++) {
          const float t = r.r(0, TAU), w = sqrtf(r.f()) * .62f, h = .26f * (1 - w / .66f);
          MB p = q;
          p.X = q.X * mTrans({.85f + cosf(t) * w, h * r.f(), .62f + sinf(t) * w * .7f}) * mQuat(qaxis(norm(vec3{r.r(-1, 1), 1, r.r(-1, 1)}), r.r(0, TAU)));
          p.st = S(i % 3 == 0 ? st.wall.col : i % 3 == 1 ? 0x8c8272u : st.dado.col, M_STONE, .95f, 0, .4f);
          p.box({0, .03f, 0}, {r.r(.04f, .11f), r.r(.02f, .05f), r.r(.03f, .08f)});
        }
        lump(q, {-1.15f, 0, 0}, {.1f, 2.2f, .7f}, SF_WOOD);
        break;
      }
      case 'G': Kit::decal(q, {-1.1f, 1.05f + r.r(-.1f, .3f), .012f}, {2.2f, 0, 0}, {0, .92f, 0}, Kit::tTags[r.i(8)]); break;
      default: break;
    }
  }
  // Runs the mix along a wall. `free(s)` says where nothing may hang or stand.
  template <class F>
  void along(const char *mix, float s0, float s1, float mid, float o, float to, float y, const MetroStyle &st, int stop, F &&free) {
    const int n = (int)strlen(mix);
    if (!n || Kit::tMtStop[stop].tablet.z == 0) return;
    for (int i = -20; i <= 20; i++) {
      const float s = mid + i * BAY;
      if (s < s0 + 1.8f || s > s1 - 1.8f || !mine(s)) continue;
      const char c = mix[((i + (to > 0 ? n / 2 : 0)) % n + n) % n];
      Rng r((uint32_t)(s * 7 + o * 31));
      if (free(s, c == 'O' || c == 'D' || c == 'C' || c == 'M' || c == 'E' ? .9f : c == 'S' || c == 'Z' ? 2.05f : 1.75f)) bay(c, s, o, to, y, stop, st, Kit::tMtStop[stop], r);
    }
  }

  // A clock with two faces under the ceiling. Its hands are where they stopped or are about right: nobody has set it since summer.
  void clock(float s, float o, float top) {
    if (!mine(s)) return;
    Wreckable one(*this, FIT_SIGN, 0x141414);
    for (int t = 0; t < 2; t++) {
      MB n = spot(s, o, top - .78f, false, t ? -PI / 2 : PI / 2);
      if (!t) {
        n.st = S(0x141414, M_METAL, .45f);
        n.cyl({0, 0, -.06f}, {0, 0, .06f}, .31f, .31f, 24);
        n.cyl({0, .3f, 0}, {0, .78f, 0}, .018f, .018f, 7, false);
      }
      Kit::decal(n, {-.2f, -.2f, .068f}, {.4f, 0, 0}, {0, .4f, 0}, Kit::tMtClock, .22f);
      n.st = S(0x141414, M_PLAIN, .4f);
      for (int j = 0; j < 2; j++) {
        const float a = j ? 2.1f : 5.03f, l = j ? .145f : .095f, w = j ? .007f : .011f, z = .074f + .004f * j;
        const vec3 d{sinf(a), cosf(a), 0}, p{cosf(a) * w, -sinf(a) * w, 0};
        n.quadFacing(vec3{0, 0, z} - p, vec3{0, 0, z} + p, d * l + p + vec3{0, 0, z}, d * l - p + vec3{0, 0, z}, {0, 0, 1});
      }
    }
  }
  // What people drop, mostly along the wall: the more, the less anybody cleans.
  void litter(float s0, float s1, float o, float to, float y, float wear) {
    for (float s = from(s0, 1.5f); s < s1; s += 1.5f) {
      Rng r((uint32_t)(s * 17 + o * 5));
      if (!r.chance(wear * .8f)) continue;
      MB q = spot(s + r.r(-.6f, .6f), o + to * r.r(.15f, 1.1f) * r.f(), y, false, r.r(0, TAU));
      switch (r.i(4)) {
        case 0: Kit::decal(q, {-.16f, .009f, .2f}, {.32f, 0, 0}, {0, 0, -.4f}, Kit::tNews[r.i(4)]); break;
        case 1:
          q.st = S(r.chance(.5f) ? 0xe8e2d2 : 0x2a5a8c, M_PLAIN, .7f);
          q.cyl({-.05f, .036f, 0}, {.05f, .036f, .01f}, .028f, .036f, 9);
          break;
        case 2:
          q.st = S(0xd8d0ba, M_PLAIN, .9f);
          q.X = q.X * mTrans({0, .035f, 0}) * mQuat(qaxis(norm(vec3{1, .3f, .6f}), r.r(0, 3)));
          q.ball({0, 0, 0}, {.05f, .035f, .042f}, 6, 4);
          break;
        default:
          q.st = S(r.chance(.5f) ? 0xb02020 : 0x208040, M_METAL, .35f, 0, .6f);
          q.cyl({-.06f, .033f, 0}, {.06f, .033f, 0}, .032f, .032f, 10);
          break;
      }
    }
  }

  // ---- the rooms -----------------------------------------------------------------------
  void track(float s0, float s1, float o, float y, float inner) {  // inner: the way to the middle of the line
    m.st = S(0xa4a6a6, M_METAL, .35f, 0, .45f);
    for (float e : {-.7525f, .7525f}) {
      bar(s0, s1, o + e - .036f, o + e + .036f, y - .04f, y, BELOW | BACK | AHEAD);
      if (!fine) continue;
      m.st = S(0x4a3026, M_METAL, .8f);
      bar(s0, s1, o + e - .012f, o + e + .012f, y - .15f, y - .04f, BELOW | ABOVE | BACK | AHEAD);
      bar(s0, s1, o + e - .065f, o + e + .065f, y - .17f, y - .15f, BELOW | BACK | AHEAD);
      m.st = S(0xa4a6a6, M_METAL, .35f, 0, .45f);
    }
    if (!fine) return;
    m.st = S(0x5b4a40, M_METAL, .6f);
    const float t = o + inner * 1.28f;  // the third rail under its board
    std::vector<Rect> gap;  // where trains cross over it ends
    if (const vec2 e = metro::turns(line); metro::loops(line) && e.x < e.y) {
      const float c = (metro::SWITCH_0 + metro::SWITCH_1) / 2, h = (metro::SWITCH_1 - metro::SWITCH_0) / 2 - 3;
      for (float w : {e.x + c, e.y - c}) gap.push_back({w - h, 0, w + h, 1});
    }
    const auto pieces = carve({s0, 0, s1, 1}, gap);
    for (const Rect &r : pieces) bar(r.u0, r.u1, t - .035f, t + .035f, y - .02f, y + .09f, BELOW);
    m.st = S(0x8f8570, M_WOOD, .9f);
    for (const Rect &r : pieces) bar(r.u0, r.u1, t - .12f, t + .12f, y + .15f, y + .19f, 0);
    m.st = S(0x2f2923, M_WOOD, .95f);
    for (float s = from(s0, .66f); s < s1; s += .66f) bar(s - .11f, s + .11f, o - 1.3f, o + 1.3f, y - BALLAST - .02f, y - .17f, BELOW);
    m.st = S(0x6c6250, M_METAL, .8f);
    for (float s = from(s0, 2.64f); s < s1; s += 2.64f)
      if (!hits(gap, s, .05f)) bar(s - .04f, s + .04f, t - .1f, t - .07f, y - .17f, y + .16f, BELOW);
  }
  // Rails that run out of the straight: path(s) gives their o. A hair lower and narrower than the others, in which they begin and end.
  template <class F>
  void bent(F &&path, float c0, float c1, int n, float s0, float s1, float y) {
    for (int i = 0; i < n; i++) {
      const float a0 = lerp(c0, c1, (float)i / n), a1 = lerp(c0, c1, (float)(i + 1) / n), mid = (a0 + a1) / 2;
      if (!mine(mid) || mid < s0 || mid >= s1) continue;
      const float o0 = path(a0), o1 = path(a1);
      for (float g : {-.7525f, .7525f}) {
        const float v = y - .006f;
        const vec3 up{0, 1, 0}, A = at(a0, o0 + g - .030f, v), B = at(a1, o1 + g - .030f, v), C = at(a1, o1 + g + .030f, v), D = at(a0, o0 + g + .030f, v), d{0, .13f, 0};
        m.quadFacing(A, B, C, D, up);
        if (!fine) continue;
        const vec3 side = norm(D - A), in = side * .012f;  // leaning in, so that they share no plane with a rail they run along
        m.quadFacing(D, C, C - d - in, D - d - in, side);
        m.quadFacing(A, B, B - d + in, A - d + in, -side);
      }
    }
  }
  // The rails of the switches, a hair lower and narrower than the others, in which they begin and end.
  void crossing(float s0, float s1, float y) {
    if (!metro::loops(line)) return;
    const vec2 e = metro::turns(line);
    if (e.x >= e.y) return;
    m.st = S(0xa4a6a6, M_METAL, .35f, 0, .45f);
    for (int dir : {1, -1}) {
      const float c0 = dir > 0 ? e.x + metro::SWITCH_0 : e.y - metro::SWITCH_1;
      bent([&](float s) { return metro::trackAt(line, dir, s); }, c0, c0 + metro::SWITCH_1 - metro::SWITCH_0, 28, s0, s1, y);
    }
  }
  void tunnel(const Space &q) {
    const float s0 = std::max(q.s0, a), s1 = std::min(q.s1, b), y = q.ya;
    if (s1 <= s0) return;
    const bool box = metro::lineDefs()[line].form == metro::BOX, station = q.stop >= 0;
    if (box)
      for (float e : {-1.f, 1.f}) track(s0, s1, e * metro::BOX_TRACK, y, -e);
    else track(s0, s1, q.o0 > 0 ? metro::TUBE_TRACK : -metro::TUBE_TRACK, y, q.o0 > 0 ? -1.f : 1.f);  // not the middle of the space: beside a platform it is wider on one side
    if (box) crossing(s0, s1, y);
    if (!box && !station) lining(q, s0, s1);
    if (!fine) return;
    if (!box && !station) return tube(q, s0, s1);
    const MetroStyle *st = styleOf(q);
    const unsigned paint = station && st ? st->steel : 0x4e4a42;
    if (box)
      for (float s = from(s0, BAY); s < s1; s += BAY) {  // steel between the tracks carries the roof, but where trains cross over only the beams do
        if (metro::switches(line, s)) {
          m.st = S(paint, M_METAL, .65f);
          bar(s - .1f, s + .1f, q.o0, q.o1, y + q.h - .3f, y + q.h, ABOVE);
          continue;
        }
        m.st = S(paint, M_METAL, .65f);
        bar(s - .13f, s + .13f, -.15f, -.125f, y - BALLAST, y + q.h - .3f, BELOW | ABOVE);
        bar(s - .13f, s + .13f, .125f, .15f, y - BALLAST, y + q.h - .3f, BELOW | ABOVE);
        bar(s - .014f, s + .014f, -.125f, .125f, y - BALLAST, y + q.h - .3f, BELOW | ABOVE | LEFT | RIGHT);
        block(s - .13f, s + .13f, -.15f, .15f, y - BALLAST, y + q.h, SF_METAL, true);
        bar(s - .1f, s + .1f, q.o0, q.o1, y + q.h - .3f, y + q.h, ABOVE);
      }
    if (station || !box) return;
    // A raised walk on both sides, down to the track wherever a door opens beside it.
    for (float e : {-1.f, 1.f}) {
      std::vector<Rect> doors;
      for (const Space *p : all)
        if (p->kind == metro::SP_ADIT && fabsf((e > 0 ? p->o0 : p->o1) - e * metro::BOX_HW) < .05f) doors.push_back({p->s0 - .3f, 0, p->s1 + .3f, 1});
      const float i0 = e * (metro::BOX_EDGE + .12f), i1 = e * metro::BOX_HW, lo = std::min(i0, i1), hi = std::max(i0, i1), top = y + metro::PLAT_H;
      std::vector<Rect> gaps = doors;
      for (Rect &d : gaps) d.u0 -= STEPS_L, d.u1 += STEPS_L;
      for (const Rect &r : carve({s0, 0, s1, 1}, gaps)) {
        m.st = plain(0x6e695f);
        level(1, r.u0, r.u1, lo, hi, top, top);
        m.st = plain(0x4a463f);
        side(i0, -e, r.u0, r.u1, y - BALLAST, top);
        block(r.u0, r.u1, lo, hi, y - .5f, top);
        m.st = S(0xa88a2c, M_PAINT, .8f);
        level(1, r.u0, r.u1, std::min(i0 + e * .02f, i0 + e * .12f), std::max(i0 + e * .02f, i0 + e * .12f), top + .006f, top + .006f);
        m.st = S(0x7b7a72, M_METAL, .6f);
        const auto c = cuts(r.u0, r.u1);
        for (size_t i = 1; i < c.size(); i++) m.cyl(at(c[i - 1], i1 - e * .08f, top + .97f), at(c[i], i1 - e * .08f, top + .97f), .024f, .024f, 6, false);
      }
      for (const Rect &d : doors) {
        if (!mine((d.u0 + d.u1) / 2)) continue;
        for (float w : {-1.f, 1.f}) {
          const float foot = w < 0 ? d.u0 : d.u1, head = foot + w * STEPS_L;
          steps(foot, head, lo, hi, y - BALLAST, top, y - BALLAST, plain(0x6e695f), plain(0x4a463f), 0xa88a2c);
        }
        const float mid = (d.u0 + d.u1) / 2;
        MB q2 = spot(mid, i1, y, e > 0);
        Kit::decal(q2, {-.64f, 2.26f, .02f}, {1.28f, 0, 0}, {0, .32f, 0}, e > 0 ? Kit::tMtExitUp : Kit::tMtStaff, .10f);
        q2.st = S(0x2a50ff, M_GLOW, .4f, .9f);  // the blue lamp over a telephone
        q2.ball({1.5f, 2.9f, .12f}, {.09f, .11f, .09f}, 10, 7);
        q2.st = S(0x1846a0, M_METAL, .5f);
        q2.bbox({1.28f, 2.25f, 0}, {1.72f, 2.7f, .16f}, 16);
        Kit::decal(q2, {1.3f, 2.37f, .166f}, {.4f, 0, 0}, {0, .2f, 0}, Kit::tMtPhone, .1f);
        light(mid, e * 4.4f, y + 3.f, vec3{.25f, .4f, 1.f} * 1.3f, 7);
      }
    }
    for (float s = from(s0, BAY); s < s1; s += BAY)  // ribs on the walls under the roof beams
      for (float e : {-1.f, 1.f}) {
        bool door = false;
        for (const Space *p : all) door |= p->kind == metro::SP_ADIT && s > p->s0 - .25f && s < p->s1 + .25f && (p->o0 + p->o1) * e > 0;
        if (door) continue;
        m.st = S(0x4e4a42, M_METAL, .7f);
        const float i = e * metro::BOX_HW;
        bar(s - .1f, s + .1f, std::min(i, i - e * .1f), std::max(i, i - e * .1f), y + metro::PLAT_H, y + q.h - .3f, BELOW | ABOVE | (e > 0 ? RIGHT : LEFT));
      }
    // Cables on the left, mains on the right.
    for (int i = 0; i < 4; i++) {
      m.st = S(i == 2 ? 0x5c2a22 : 0x1d1e20, M_RUBBER, .8f);
      const float v = y + 2.75f + i * .16f;
      bar(s0, s1, -metro::BOX_HW + .1f, -metro::BOX_HW + .165f, v, v + .065f, BACK | AHEAD);
    }
    m.st = S(0x6a6d68, M_METAL, .6f);
    for (float s = from(s0, BAY / 2); s < s1; s += BAY / 2) bar(s - .02f, s + .02f, -metro::BOX_HW, -metro::BOX_HW + .2f, y + 2.68f, y + 2.72f);
    const auto c = cuts(s0, s1);
    for (size_t i = 1; i < c.size(); i++) {
      m.st = S(0x7a2c22, M_METAL, .6f);
      m.cyl(at(c[i - 1], metro::BOX_HW - .2f, y + 3.6f), at(c[i], metro::BOX_HW - .2f, y + 3.6f), .075f, .075f, 8, false);
      m.st = S(0x55594f, M_METAL, .6f);
      m.cyl(at(c[i - 1], metro::BOX_HW - .2f, y + 3.35f), at(c[i], metro::BOX_HW - .2f, y + 3.35f), .04f, .04f, 6, false);
    }
    for (float s = from(s0, BAY * 3); s < s1; s += BAY * 3) {  // work lights, now on one side, now on the other
      const int i = (int)roundf(s / (BAY * 3));
      const float e = i & 1 ? 1.f : -1.f;
      MB q2 = spot(s + BAY / 2, e * metro::BOX_HW, y + 2.35f, e > 0);
      if (!mine(s + BAY / 2)) continue;
      q2.st = S(0x50524e, M_METAL, .6f);
      q2.cyl({0, 0, 0}, {0, 0, .1f}, .08f, .07f, 10);
      q2.st = S(vec3{1.f, .74f, .42f}, M_GLOW, .4f, .7f);
      q2.ball({0, 0, .16f}, {.07f, .07f, .09f}, 8, 6);
      light(s + BAY / 2, e * 4.3f, y + 2.4f, vec3{1.25f, .82f, .44f}, 12);
      if (i % 2 == 0) {  // how far it is, every 27 m
        MB d = spot(s - .8f, metro::BOX_HW, y + 1.9f, true);
        d.st = S(0xe8e4d4, M_PAINT, .7f);
        d.bbox({-.3f, 0, 0}, {.3f, .24f, .02f}, 16);
        Kit::decal(d, {-.28f, .02f, .026f}, {.56f, 0, 0}, {0, .2f, 0}, Kit::tMtRoom[metro::SP_TUNNEL]);
      }
    }
    for (float s = from(s0, BAY * 24); s < s1; s += BAY * 24)  // a signal for each track, on the right as its trains see it
      for (float e : {-1.f, 1.f}) {
        MB q2 = spot(s + 1.2f, e * (metro::BOX_HW - .26f), y + 1.6f, e < 0);
        q2.st = S(0x1a1b1c, M_METAL, .6f);
        q2.bbox({-.1f, 0, -.14f}, {.12f, .95f, .14f});
        q2.cyl({0, -.5f, 0}, {0, 0, 0}, .035f, .035f, 8, false);
        lump(q2, {-.13f, -.5f, -.14f}, {.12f, .95f, .14f});
        static const unsigned col[] = {0x40ff80, 0xffb020, 0xff3020};
        for (int j = 0; j < 3; j++) {
          q2.st = S(rgb(col[j]) * (j ? .18f : 1.f), M_GLOW, .4f, j ? .0f : .9f);
          q2.cyl({-.1f, .78f - j * .29f, 0}, {-.13f, .78f - j * .29f, 0}, .085f, .085f, 12);
        }
      }
  }
  static constexpr float STEPS_L = 8 * .28f;
  std::vector<Rect> flights(float o0, float o1, float pad) const {  // where stairs take up a floor between two offsets, as (s0, s1)
    std::vector<Rect> v;
    for (const Space *p : all)
      if (metro::climbs(p->kind) && p->o1 > o0 && p->o0 < o1) v.push_back({p->s0 - pad, 0, p->s1 + pad, 1});
    return v;
  }
  static bool hits(const std::vector<Rect> &v, float s, float half) {
    return std::any_of(v.begin(), v.end(), [&](const Rect &r) { return s + half > r.u0 && s - half < r.u1; });
  }
  std::vector<Rect> doorsAt(float o) const {
    std::vector<Rect> v;
    for (const Space *p : all)
      if (p->kind == metro::SP_ADIT && (fabsf(p->o0 - o) < .05f || fabsf(p->o1 - o) < .05f)) v.push_back({p->s0 - .15f, 0, p->s1 + .15f, 1});
    return v;
  }
  void platform(const Space &q) {
    if (!fine) return;
    if (metro::lineDefs()[line].form == metro::TUBES) return island(q);
    const MetroStyle &y = *styleOf(q);
    const float e = q.o0 > 0 ? 1.f : -1.f, wall = e * metro::BOX_WALL, edge = e * metro::BOX_EDGE, mid = (q.s0 + q.s1) / 2, f = q.ya, top = f + q.h, s0 = std::max(q.s0, a), s1 = std::min(q.s1, b);
    if (s1 <= s0) return;
    auto lane = [&](float w0, float w1, float v) { level(1, s0, s1, std::min(edge + e * w0, edge + e * w1), std::max(edge + e * w0, edge + e * w1), f + v, f + v); };
    const bool shut = metro::stopDefs()[q.stop].flags & metro::ST_CLOSED;  // nothing has been done here since
    m.st = shut ? S(0xb9ad8c, M_PAINT, .9f) : S(0xd8a61c, M_TILE, .6f, 0, TL_MOSAIC / 8.f);  // yellow studs along the edge
    lane(.1f, shut ? .2f : .7f, .006f);
    m.st = plain(0x9a958a);
    lane(0, .1f, .006f);
    k.rail({at(s0, edge, f), at(s1, edge, f)}, SF_CONCRETE, "Platform Edge");
    const auto stairs = flights(q.o0, q.o1, .5f);
    const auto doors = doorsAt(wall);
    for (float s = from(s0, BAY); s < s1; s += BAY) {
      if (s < q.s0 + 1 || s > q.s1 - 1 || hits(stairs, s, .2f)) continue;
      column(s, edge + e * .95f, f, top, y);
      if (!shut && (int)roundf(s / BAY) % 2 == 0)
        for (float t : {-1.f, 1.f}) {
          MB n = spot(s + t * (y.column == MC_TILED ? .25f : y.column == MC_ROUND ? .25f : .16f), edge + e * .95f, f + 1.75f, false, t > 0 ? -PI / 2 : PI / 2);
          n.st = S(0x141414, M_METAL, .5f);
          n.bbox({-.2f, 0, -.01f}, {.2f, .32f, .01f});
          Kit::decal(n, {-.2f, 0, .016f}, {.4f, 0, 0}, {0, .32f, 0}, Kit::tMtStop[q.stop].number, .05f);
        }
    }
    along(y.plat, q.s0, q.s1, mid, wall, -e, f, y, q.stop, [&](float s, float half) { return !hits(doors, s, half); });
    for (const Rect &d : doors)
      if (const float s = (d.u0 + d.u1) / 2; mine(s)) doorFrame(s, wall, -e, f, y.steel, Kit::tMtStaff);
    const float step = y.lamp == ML_TROUGH ? BAY : BAY / 2;
    for (float s = from(s0, step) + step / 2; s < s1 + step; s += step)
      if (shut && (int)floorf(s / step) % 6 != 0) continue;  // a few lamps for the men of the track gang
      else if (s > q.s0 + .7f && s < q.s1 - .7f) lamp(s, edge + e * 2.45f - (hits(stairs, s, .7f) ? e * 1.9f : 0), y.roof == MR_JACK ? top - .17f : top - .01f, y, shut || (int)floorf(s / step) % (y.lamp == ML_TROUGH ? 2 : 4) == 0);
    for (float u : {-15.5f, 15.5f})  // which way the trains go
      if (!shut && mine(mid + u)) {
        Wreckable one(*this, FIT_SIGN, 0x141414);
        for (int t = 0; t < 2; t++) {
          MB n = spot(mid + u, edge + e * 2.3f, top - .62f, false, t ? -PI / 2 : PI / 2);
          n.st = S(0x141414, M_METAL, .5f);
          if (!t) {
            n.bbox({-1.45f, -.02f, -.05f}, {1.45f, .46f, .05f});
            for (float x : {-1.2f, 1.2f}) n.bbox({x - .015f, .46f, -.015f}, {x + .015f, .62f, .015f}, 12);
          }
          Kit::decal(n, {-1.44f, 0, .058f}, {2.88f, 0, 0}, {0, .45f, 0}, Kit::tMtStop[q.stop].hang[e > 0 ? 0 : 1], .18f);
        }
      }
    if (!shut) {
      clock(mid, edge + e * 2.3f, top);
      litter(s0, s1, wall - e * .1f, -e, f, y.wear);
    }
    for (float t : {-1.f, 1.f})  // where the public part ends
      if (const float s = t > 0 ? q.s1 - .25f : q.s0 + .25f; mine(s)) {
        // A gate on the way into the tunnel, hinged at the wall and left ajar: the gang has to get by, and so may others.
        MB n = spot(s, e * (metro::BOX_HW + .02f), f, false, atan2f(-e * .42f, -t * .907f));
        n.st = S(0xd8a61c, M_METAL, .5f);
        for (float v : {.5f, .95f}) n.bbox({.04f, v, -.018f}, {.80f, v + .05f, .018f}, 1 | 2);
        for (float x : {0.f, .80f}) n.bbox({x, 0, -.02f}, {x + .04f, 1.0f, .02f}, 4);
        for (float z : {-1.f, 1.f}) Kit::decal(n, {.42f - z * .3f, .56f, z * .026f}, {z * .6f, 0, 0}, {0, .3f, 0}, Kit::tMtDoNot);
        lump(n, {0, 0, -.03f}, {.84f, 1.f, .03f});
      }
  }
  // The platform between two tubes: both edges are tracks, the middle holds the escalators.
  void island(const Space &q) {
    const MetroStyle &y = *styleOf(q);
    const float f = q.ya, top = f + q.h, mid = (q.s0 + q.s1) / 2, s0 = std::max(q.s0, a), s1 = std::min(q.s1, b), lid = top - (y.roof == MR_JACK ? .17f : .01f);
    if (s1 <= s0) return;
    const auto wells = flights(-metro::WELL_HW, metro::WELL_HW, .4f);
    std::string far;  // on the wall behind the rails only what hangs flat
    for (const char *c = y.plat; *c; c++) far += *c == 'T' || *c == 'O' || *c == 'Z' || *c == '_' ? *c : 'A';
    for (float e : {-1.f, 1.f}) {
      const float edge = e * metro::TUBE_EDGE;
      auto lane = [&](float w0, float w1) { level(1, s0, s1, std::min(edge - e * w0, edge - e * w1), std::max(edge - e * w0, edge - e * w1), f + .006f, f + .006f); };
      m.st = S(0xd8a61c, M_TILE, .6f, 0, TL_MOSAIC / 8.f);
      lane(.1f, .7f);
      m.st = plain(0x9a958a);
      lane(0, .1f);
      k.rail({at(s0, edge, f), at(s1, edge, f)}, SF_CONCRETE, "Platform Edge");
      const float wall = e * (metro::TUBE_TRACK + metro::TUBE_R);
      along(far.c_str(), q.s0, q.s1, mid, wall, -e, f, y, q.stop, [](float, float) { return true; });
      for (const Rect &w : wells) along(y.side, w.u0 + 1.5f, w.u1 - 1.5f, mid, e * metro::WELL_HW, e, f, y, q.stop, [&](float s, float half) { return std::min(wellTop(q, s - half), wellTop(q, s + half)) > f + 2.9f; });
      for (float s = from(s0, BAY) + BAY / 2; s < s1 + BAY; s += BAY)
        if (s > q.s0 + .7f && s < q.s1 - .7f) lamp(s, e * 2.75f, lid, y, ((int)floorf(s / BAY) + (e > 0)) % 2 == 0, 1.25f);
      for (float u : {-15.5f, 15.5f})
        if (mine(mid + u)) {
          Wreckable one(*this, FIT_SIGN, 0x141414);
          for (int t = 0; t < 2; t++) {
            MB n = spot(mid + u, e * 2.85f, top - .62f, false, t ? -PI / 2 : PI / 2);
            n.st = S(0x141414, M_METAL, .5f);
            if (!t) {
              n.bbox({-1.05f, -.02f, -.05f}, {1.05f, .35f, .05f});
              for (float x : {-.9f, .9f}) n.bbox({x - .015f, .35f, -.015f}, {x + .015f, .62f, .015f}, 12);
            }
            Kit::decal(n, {-1.04f, 0, .058f}, {2.08f, 0, 0}, {0, .33f, 0}, Kit::tMtStop[q.stop].hang[e > 0 ? 0 : 1], .18f);
          }
        }
    }
    for (float s = from(s0, BAY); s < s1; s += BAY)  // one row of columns where there are no escalators
      if (s > q.s0 + 1.5f && s < q.s1 - 8 && !hits(wells, s, .5f) && (int)roundf(s / BAY) % 2 == 0) column(s, 0, f, top, y);
    static const char *const MID = "KBBI";  // at the ends, clear of the escalators and of the cabin
    const float where[] = {-33.5f, -29.5f, 29.2f, 0};
    clock(mid - 1.6f, 0, top);
    for (float e : {-1.f, 1.f}) litter(s0, s1, e * 1.9f, e, f, y.wear);
    for (int i = 0; i < 4; i++) {
      float s = mid + where[i];
      const float c = roundf(s / (BAY * 2)) * BAY * 2;
      if (fabsf(s - c) < 1.6f) s = c + (s < c ? -1.6f : 1.6f);
      if (mine(s)) piece(MID[i], s, f, q, y);
    }
    for (const Space *p : all)  // the cabin for the staff stands free
      if (p->kind == metro::SP_STAFF && p->stop == q.stop && mine((p->s0 + p->s1) / 2)) {
        const float T = .12f, h = f + p->h + .15f;
        m.st = tile(y.dado, y.wear);
        bar(p->s0 - T, p->s1 + T, p->o0 - T, p->o1 + T, f, f + 1.1f, ABOVE | BELOW);
        m.st = tile(y.wall, y.wear);
        bar(p->s0 - T, p->s1 + T, p->o0 - T, p->o1 + T, f + 1.1f, h, BELOW);
        block(p->s0 - T, p->s1 + T, p->o0 - T, p->o1 + T, f, h);  // its own walls are open towards the platform, so this is what stops one
        for (float e : {-1.f, 1.f}) picture(e * (p->o1 + T), e, (p->s0 + p->s1) / 2, f + 1.45f, .9f, .34f, Kit::tMtStaff);
      }
  }
  // How high the closed body under an escalator reaches beside place s of a platform.
  float wellTop(const Space &q, float s) const {
    for (const Space *p : all)
      if (p->kind == metro::SP_ESCALATOR && p->stop == q.stop && s > p->s0 && s < p->s1) return beltY(*p, s);
    return q.ya;
  }
  static float beltY(const Space &q, float s) { return lerp(q.ya, q.yb, sat((s - q.s0 - metro::BELT_END) / (q.s1 - q.s0 - 2 * metro::BELT_END))); }
  // Two moving stairs in an open shaft. What stands still is here; the steps are drawn by Metro, which also takes along who stands on them.
  void escalator(const Space &q) {
    if (!mine((q.s0 + q.s1) / 2)) return;
    const MetroStyle &y = *styleOf(q);
    const bool up = q.yb > q.ya;
    const float lo = std::min(q.ya, q.yb), hi = std::max(q.ya, q.yb), foot = up ? q.s0 + metro::BELT_END : q.s1 - metro::BELT_END, head = up ? q.s1 - metro::BELT_END : q.s0 + metro::BELT_END, d = up ? 1.f : -1.f, W = metro::WELL_HW, under = lo + metro::TUBE_HALL_H;
    auto run = [&](float o0, float o1, float v0, float v1, int skip = 0) {  // a bar that climbs with the steps
      const float p = std::min(foot, head), r = std::max(foot, head), h0 = up ? lo : hi, h1 = up ? hi : lo;
      if (!(skip & ABOVE)) level(1, p, r, o0, o1, h0 + v1, h1 + v1);
      if (!(skip & LEFT)) side(o0, -1, p, r, h0 + v0, h0 + v1, h1 + v0, h1 + v1);
      if (!(skip & RIGHT)) side(o1, 1, p, r, h0 + v0, h0 + v1, h1 + v0, h1 + v1);
    };
    // the body below, closed down to the platform
    const float cut = lerp(foot, head, metro::TUBE_HALL_H / (hi - lo));
    m.st = tile(y.dado, y.wear);
    for (float e : {-1.f, 1.f}) {
      if (up) side(e * W, e, foot, cut, lo, lo + .001f, lo, under);
      else side(e * W, e, cut, foot, lo, under, lo, lo + .001f);
      side(e * W, e, std::min(cut, up ? q.s1 : q.s0), std::max(cut, up ? q.s1 : q.s0), lo, under);
    }
    across(up ? q.s1 : q.s0, d, -W, W, lo, under);
    block(std::min(cut, up ? q.s1 : q.s0), std::max(cut, up ? q.s1 : q.s0), -W, W, lo, lo + 2.9f);
    // the shaft above it
    m.st = tile(y.wall, y.wear);
    for (float e : {-1.f, 1.f}) {
      side(e * W, -e, q.s0, q.s1, under, hi);
      block(q.s0, q.s1, e > 0 ? W : -W - .2f, e > 0 ? W + .2f : -W, under, hi);
    }
    across(up ? q.s0 : q.s1, d, -W, W, under, hi);
    block(up ? q.s0 - .2f : q.s1, up ? q.s0 : q.s1 + .2f, -W, W, under, hi);
    m.st = S(0x8f9496, M_METAL, .35f, 0, .5f);  // the plate at the top
    level(1, std::min(head, up ? q.s1 : q.s0), std::max(head, up ? q.s1 : q.s0), -W, W, hi, hi);
    block(std::min(head, up ? q.s1 : q.s0), std::max(head, up ? q.s1 : q.s0), -W, W, hi - .3f, hi, SF_METAL);
    ramp(foot, head, -W, W, lo, hi, .3f, 0, SF_METAL);
    m.st = S(0x17181a, M_METAL, .6f);
    for (float e : {-1.f, 1.f}) {
      const float o = e * metro::BELT_O, p = std::min(foot, head), r = std::max(foot, head);
      level(1, p, r, o - metro::BELT_HW, o + metro::BELT_HW, (up ? lo : hi) - .24f, (up ? hi : lo) - .24f);
    }
    // three balustrades with their handrails
    static const float B[3][2] = {{-metro::WELL_HW + .002f, -metro::BELT_O - metro::BELT_HW}, {-metro::BELT_O + metro::BELT_HW, metro::BELT_O - metro::BELT_HW}, {metro::BELT_O + metro::BELT_HW, metro::WELL_HW - .002f}};
    for (const auto &v : B) {
      const float c = (v[0] + v[1]) / 2, h = .92f;
      m.st = S(0xa4a8a8, M_METAL, .32f, 0, .55f);
      run(v[0], v[1], -.3f, .2f);
      m.st = S(y.trim, M_METAL, .45f, 0, .3f);
      run(c - .07f, c + .07f, .2f, h);
      m.st = S(0x121214, M_RUBBER, .6f);
      run(c - .05f, c + .05f, h, h + .06f);
      ramp(foot, head, c - .07f, c + .07f, lo + h, hi + h, h, 0, SF_METAL, true);
      for (int i = 0; i < 2; i++) {  // and where they level out
        const float s = i ? head : foot, t = s + (i ? d : -d) * .85f, v0 = i ? hi : lo;
        m.st = S(0xa4a8a8, M_METAL, .32f, 0, .55f);
        bar(std::min(s, t), std::max(s, t), v[0], v[1], v0, v0 + .2f, BELOW);
        m.st = S(y.trim, M_METAL, .45f, 0, .3f);
        bar(std::min(s, t), std::max(s, t), c - .07f, c + .07f, v0 + .2f, v0 + h, BELOW);
        m.st = S(0x121214, M_RUBBER, .6f);
        bar(std::min(s, t), std::max(s, t) + .0f, c - .05f, c + .05f, v0 + h, v0 + h + .06f, BELOW);
        block(std::min(s, t), std::max(s, t), c - .07f, c + .07f, v0, v0 + h, SF_METAL, true);
      }
    }
    if (!fine) return;
    if (const auto &art = Kit::tMtStop[q.stop]; art.tablet.z != 0) {  // the end of the body below is the first thing one sees from that part of the platform
      MB w = spot(up ? q.s1 : q.s0, 0, lo, false, -d * PI / 2);
      Kit::decal(w, {-1.5f, 2.5f, .012f}, {3, 0, 0}, {0, .94f, 0}, art.tablet);
      for (int i = 0; i < 3; i++) {
        const float x = (i - 1) * 1.02f;
        w.st = S(0x8c8e8e, M_METAL, .4f, 0, .5f);
        w.bbox({x - .43f, 1.11f, 0}, {x + .43f, 2.29f, .02f}, 16);
        Kit::decal(w, {x - .39f, 1.15f, .032f}, {.78f, 0, 0}, {0, 1.1f, 0}, Kit::tPosters[(i * 4 + q.stop * 3 + (up ? 5 : 0)) % 12]);
      }
    }
    for (float e : {-1.f, 1.f}) {  // comb plates; green where one may step on, red where not
      const float o = e * metro::BELT_O, w = metro::beltWay(q, o);
      for (int i = 0; i < 2; i++) {
        const float s = i ? head : foot, v = i ? hi : lo;
        m.st = S(0xd8a61c, M_METAL, .5f);
        level(1, s + (i ? d : -d) * .35f - .35f, s + (i ? d : -d) * .35f + .35f, o - metro::BELT_HW, o + metro::BELT_HW, v + .008f, v + .008f);
        MB l = spot(s + (i ? d : -d) * .86f, e * (metro::WELL_HW - .18f), v + .55f);
        l.st = S((w > 0) == (i == 0) ? 0x40ff80 : 0xff3020, M_GLOW, .4f, .7f);
        l.ball({0, 0, 0}, {.05f, .05f, .05f}, 8, 6);
      }
      // pictures up the wall of the shaft, each a little higher than the last
      for (int i = 0; i < 6; i++) {
        const float s = lerp(foot, head, .2f + i * .12f), v = lerp(lo, hi, .2f + i * .12f) + 1.45f;
        if (v > under + .1f && v + .9f < hi) picture(e * W, -e, s, v, .62f, .86f, Kit::tPosters[(i * 5 + (e > 0) + q.stop) % 12]);
      }
      railing(up ? q.s0 : q.s1, e * (W + .07f), hi, up ? q.s1 : q.s0, e * (W + .07f), hi, y);
    }
    railing(up ? q.s0 : q.s1, -W - .07f, hi, up ? q.s0 : q.s1, W + .07f, hi, y);
    for (float u : {.3f, .62f}) light(lerp(foot, head, u), 0, lerp(lo, hi, u) + 2.6f, y.light * 1.6f, 8.5f);
    for (float u : {.3f, .62f})
      for (float e : {-1.f, 1.f}) {
        MB n = spot(lerp(foot, head, u), e * W, lerp(lo, hi, u) + 2.75f, e > 0);
        if (lerp(lo, hi, u) + 2.9f > hi) continue;
        n.st = S(y.light, M_GLOW, .4f, .6f);
        n.ball({0, 0, .1f}, {.1f, .13f, .08f}, 10, 7);
      }
  }
  // The lining of a round tunnel: rings of cast iron with ribs. It leaves out the side of a door, so that one gets to it.
  void lining(const Space &q, float s0, float s1) {
    const float R = metro::TUBE_R - .02f, mid = (q.o0 + q.o1) / 2, in = q.o0 > 0 ? -1.f : 1.f;  // in: the side of the doors
    const int N = fine ? 12 : 6;
    std::vector<Rect> doors;
    for (const Space *p : all)
      if (p->kind == metro::SP_ADIT && p->s1 > s0 && p->s0 < s1 && (p->o0 + p->o1) * (q.o0 + q.o1) > 0) doors.push_back({p->s0 - .5f, 0, p->s1 + .5f, 1});
    auto pt = [&](int i) { const float t = lerp(-.77f, PI + .77f, (float)i / N); return vec2{mid + cosf(t) * R, 1.6f + sinf(t) * R}; };
    auto door = [&](int i) { const vec2 c = (pt(i) + pt(i + 1)) * .5f; return (c.x - mid) * in > .4f && c.y < 2.9f; };
    for (int pass = 0; pass < 2; pass++)  // beside a door, and all the rest
      for (const Rect &r : carve({s0, 0, s1, 1}, pass ? std::vector<Rect>() : doors)) {
        if (pass && doors.empty()) break;
        std::vector<Rect> part{r};
        if (pass) {
          part.clear();
          for (const Rect &d : doors) part.push_back({std::max(d.u0, s0), 0, std::min(d.u1, s1), 1});
        }
        for (const Rect &u : part) {
          const auto c = cuts(u.u0, u.u1);
          for (size_t j = 1; j < c.size(); j++)
            for (int i = 0; i < N; i++) {
              if (pass && door(i)) continue;
              const vec2 p = pt(i), w = pt(i + 1);
              const float y0 = q.floor(c[j - 1]), y1 = q.floor(c[j]);
              m.st = S(i % 2 ? 0x45484a : 0x4a4a48, M_METAL, .8f);
              const vec3 A = at(c[j - 1], p.x, y0 + p.y), B = at(c[j], p.x, y1 + p.y), C = at(c[j], w.x, y1 + w.y), D = at(c[j - 1], w.x, y0 + w.y);
              m.quadFacing(A, B, C, D, at(c[j - 1], mid, y0 + 1.6f) - A);
            }
        }
      }
    if (!fine) return;
    for (const Rect &d : doors)  // the edge of the lining there, as thick as the gap behind it
      for (float e : {-1.f, 1.f}) {
        const float s = e < 0 ? d.u0 : d.u1, y = q.floor(s);
        if (!mine(s) || s < q.s0 || s > q.s1) continue;
        m.st = S(0x55524a, M_METAL, .8f);
        for (int i = 0; i < N; i++)
          if (door(i)) {
            const vec2 p = pt(i), w = pt(i + 1);
            const float o = mid + in * metro::TUBE_R;
            m.quadFacing(at(s, p.x, y + p.y), at(s, o, y + p.y), at(s, o, y + w.y), at(s, w.x, y + w.y), M.frame(line, s).d * -e);
          }
      }
    for (float s = from(s0, 1.5f); s < s1; s += 1.5f) {
      if (hits(doors, s, .05f)) continue;
      const float y = q.floor(s);
      m.st = S(0x3a3c3d, M_METAL, .75f);
      for (int i = 0; i < N; i++) {
        const vec2 p = pt(i), w = pt(i + 1), c{mid, 1.6f}, pi = c + (p - c) * .965f, wi = c + (w - c) * .965f;
        m.quadFacing(at(s - .04f, pi.x, y + pi.y), at(s + .04f, pi.x, y + pi.y), at(s + .04f, wi.x, y + wi.y), at(s - .04f, wi.x, y + wi.y), at(s, mid, y + 1.6f) - at(s, pi.x, y + pi.y));
        for (float e : {-1.f, 1.f}) m.quadFacing(at(s + e * .04f, pi.x, y + pi.y), at(s + e * .04f, p.x, y + p.y), at(s + e * .04f, w.x, y + w.y), at(s + e * .04f, wi.x, y + wi.y), M.frame(line, s).d * e);
      }
    }
  }
  // What hangs and runs along a round tunnel. `out`: away from the gallery between the two.
  void tube(const Space &q, float s0, float s1) {
    const float mid = (q.o0 + q.o1) / 2, out = q.o0 > 0 ? 1.f : -1.f;
    std::vector<Rect> doors;
    for (const Space *p : all)
      if (p->kind == metro::SP_ADIT && p->s1 > s0 - 2 && p->s0 < s1 + 2 && (p->o0 + p->o1) * out > 0) doors.push_back({p->s0 - .1f, 0, p->s1 + .1f, 1});
    for (float e : {-1.f, 1.f})  // a kerb of concrete on both sides to stand on while a train goes by
      for (const Rect &r : carve({s0, 0, s1, 1}, e == -out ? doors : std::vector<Rect>())) {
        const auto c = cuts(r.u0, r.u1);
        const float i0 = mid + e * 1.9f, i1 = mid + e * (metro::TUBE_R - .03f);
        for (size_t j = 1; j < c.size(); j++) {
          const float y0 = q.floor(c[j - 1]) + .14f, y1 = q.floor(c[j]) + .14f;
          m.st = plain(0x6e695f);
          level(1, c[j - 1], c[j], std::min(i0, i1), std::max(i0, i1), y0, y1);
          m.st = plain(0x4a463f);
          side(i0, -e, c[j - 1], c[j], y0 - .45f, y0, y1 - .45f, y1);
        }
        ramp(r.u0, r.u1, std::min(i0, i1), std::max(i0, i1), q.floor(r.u0) + .14f, q.floor(r.u1) + .14f, .45f);
      }
    const auto c = cuts(s0, s1);
    for (size_t j = 1; j < c.size(); j++)
      for (int i = 0; i < 5; i++) {
        m.st = S(i == 1 ? 0x7a2c22 : i == 4 ? 0x3c6a4c : 0x1d1e20, M_RUBBER, .8f);
        const float v = 1.5f + i * .17f, o = mid + out * (sqrtf(7.18f - (v - 1.6f) * (v - 1.6f)) - .13f);
        m.cyl(at(c[j - 1], o, q.floor(c[j - 1]) + v), at(c[j], o, q.floor(c[j]) + v), .035f, .035f, 5, false);
      }
    for (float s = from(s0, BAY * 3) + BAY / 2; s < s1; s += BAY * 3) {  // work lights
      if (!mine(s)) continue;
      MB l = spot(s, mid + out * (metro::TUBE_R - .28f), q.floor(s) + 2.75f, out > 0);
      l.st = S(0x50524e, M_METAL, .6f);
      l.cyl({0, 0, -.12f}, {0, 0, .08f}, .08f, .07f, 10);
      l.st = S(vec3{1.f, .74f, .42f}, M_GLOW, .4f, .7f);
      l.ball({0, 0, .13f}, {.07f, .07f, .08f}, 8, 6);
      light(s, mid + out * 1.9f, q.floor(s) + 2.7f, vec3{1.25f, .82f, .44f}, 11);
    }
    for (float s = from(s0, BAY * 24) + 1.2f; s < s1; s += BAY * 24) {  // a signal for its trains
      if (!mine(s) || hits(doors, s, 1)) continue;
      MB g = spot(s, mid + out * (metro::TUBE_R - .55f), q.floor(s) + 2.5f, out < 0);
      g.st = S(0x1a1b1c, M_METAL, .6f);
      g.bbox({-.1f, 0, -.13f}, {.12f, .7f, .13f});
      for (int j = 0; j < 2; j++) {
        g.st = S(rgb(j ? 0xff3020 : 0x40ff80) * (j ? .18f : 1.f), M_GLOW, .4f, j ? .0f : .9f);
        g.cyl({-.1f, .52f - j * .3f, 0}, {-.13f, .52f - j * .3f, 0}, .085f, .085f, 12);
      }
    }
    for (const Rect &d : doors) {  // the blue lamp beside a door
      const float s = (d.u0 + d.u1) / 2;
      if (!mine(s)) continue;
      MB l = spot(s, mid - out * metro::TUBE_R, q.floor(s) + 2.35f, out < 0);
      l.st = S(0x2a50ff, M_GLOW, .4f, .9f);
      l.ball({0, .08f, .1f}, {.08f, .1f, .08f}, 10, 7);
      light(s, mid - out * 1.9f, q.floor(s) + 2.4f, vec3{.25f, .4f, 1.f} * 1.3f, 6);
    }
  }
  // Iron round a door from a wall at o, seen from the side `to`, with its leaf folded back.
  void doorFrame(float s, float o, float to, float y, unsigned col, vec4 name) {
    MB q = spot(s, o, y, to < 0);
    q.st = S(col, M_METAL, .5f);
    for (float x : {-.68f, .585f}) q.bbox({x, 0, -.06f}, {x + .095f, 2.28f, .05f}, 4);
    q.bbox({-.585f, 2.185f, -.06f}, {.585f, 2.28f, .05f}, 48);
    q.bbox({.69f, .01f, .03f}, {1.84f, 2.18f, .075f}, 16);
    q.st = S(0xc8ccce, M_METAL, .25f, 0, .9f);
    q.bbox({1.66f, .98f, .075f}, {1.72f, 1.12f, .12f}, 16);
    Kit::decal(q, {.9f, 1.4f, .081f}, {.72f, 0, 0}, {0, .27f, 0}, name);
  }
  // The stairs between a platform and the hall above.
  void stair(const Space &q) {
    const float foot = q.ya < q.yb ? q.s0 : q.s1, head = q.ya < q.yb ? q.s1 : q.s0, lo = std::min(q.ya, q.yb), hi = std::max(q.ya, q.yb), d = head > foot ? 1.f : -1.f;
    if (!mine((q.s0 + q.s1) / 2)) return;
    const MetroStyle &y = *styleOf(q);
    const Finish flank = tile(y.dado, y.wear);
    steps(foot, head, q.o0, q.o1, lo, hi, lo, S(0x7d7a72, M_TILE, std::min(1.f, y.wear + .2f), 0, TL_TERRAZZO / 8.f), flank, 0xd8a61c);
    m.st = flank;
    across(head, d, q.o0, q.o1, lo, lo + metro::BOX_HALL_H);
    // the edge of the floor round the well
    const float under = lo + metro::BOX_HALL_H;
    m.st = tile(y.wall, y.wear);
    for (float e : {-1.f, 1.f}) side(e < 0 ? q.o0 : q.o1, -e, q.s0, q.s1, under, hi);
    across(foot, d, q.o0, q.o1, under, hi);
    if (!fine) return;
    for (float o : {q.o0 + .06f, q.o1 - .06f}) {
      railing(foot, o, lo, head, o, hi, y, .95f);
      railing(foot + d * .05f, o, hi, head - d * .05f, o, hi, y);
    }
    railing(foot + d * .05f, q.o0 + .06f, hi, foot + d * .05f, q.o1 - .06f, hi, y);
      light(foot - d * 1.4f, (q.o0 + q.o1) / 2, lo + 2.7f, y.light * 1.5f, 7.5f);
    MB n = spot(head - d * .2f, (q.o0 + q.o1) / 2, hi + 2.3f, false, d > 0 ? -PI / 2 : PI / 2);  // over the top step, read by who comes from the middle
    n.st = S(0x141414, M_METAL, .5f);
    n.bbox({-1.1f, -.02f, -.04f}, {1.1f, .36f, .04f});
    for (float x : {-.9f, .9f}) n.bbox({x - .015f, .36f, -.015f}, {x + .015f, .7f, .015f}, 12);
    Kit::decal(n, {-1.09f, 0, .048f}, {2.18f, 0, 0}, {0, .34f, 0}, Kit::tMtStop[q.stop].hang[q.o0 > 0 ? 0 : 1], .18f);
  }
  // The stairs from the street, from the pavement down; the railing round their top belongs to the street.
  void entrance(const Space &q) {
    const metro::WayDef &w = metro::wayDefs()[q.way];
    if (!mine((q.s0 + q.s1) / 2)) return;
    const int stop = stopOf(w);
    const MetroStyle &y = metroStyle(metro::stopDefs()[stop].look);
    auto at_ = [&](float u) { return w.s + w.down * u; };
    const float mid = stairY(LAND_0), hall = metro::MEZZ_Y, d = (float)w.down, over = hall + metro::MEZZ_H;
    const Finish tread = S(0x77746c, M_TILE, 1.f, 0, TL_TERRAZZO / 8.f), skin = tile(y.wall, std::min(1.f, y.wear + .1f));
    steps(at_(LAND_0), at_(0), q.o0, q.o1, mid, CURB, mid, tread, tread, 0xd8a61c, false);
    m.st = tread;
    auto flatten = [&](float u0, float u1, float v) { level(1, std::min(at_(u0), at_(u1)), std::max(at_(u0), at_(u1)), q.o0, q.o1, v, v); };
    flatten(LAND_0, LAND_1, mid);
    block(std::min(at_(LAND_0), at_(LAND_1)), std::max(at_(LAND_0), at_(LAND_1)), q.o0, q.o1, mid - .24f, mid);
    steps(at_(FOOT), at_(LAND_1), q.o0, q.o1, hall, mid, hall, tread, tile(y.dado, y.wear), 0xd8a61c);
    m.st = tile(y.dado, y.wear);
    across(at_(LAND_1), -d, q.o0, q.o1, hall, over);
    // the shaft
    const float end = shaftEnd();
    for (float e : {-1.f, 1.f}) {
      const float o = e < 0 ? q.o0 : q.o1, in = -e, x0 = at_(0), x1 = at_(LAND_1), x2 = at_(end);
      auto wall = [&](float u0, float u1, float lo0, float hi0, float lo1, float hi1) {
        if (u0 < u1) side(o, in, u0, u1, lo0, hi0, lo1, hi1);
        else side(o, in, u1, u0, lo1, hi1, lo0, hi0);
      };
      m.st = skin;
      wall(x0, at_(metro::WAY_OPEN), over, CURB, over, CURB);
      wall(at_(metro::WAY_OPEN), x1, over, SLAB, over, SLAB);
      wall(x1, x2, over, SLAB, over, over + .001f);
      block(std::min(x0, x1), std::max(x0, x1), e < 0 ? o - .2f : o, e < 0 ? o : o + .2f, over, CURB);
      block(std::min(x1, x2), std::max(x1, x2), e < 0 ? o - .2f : o, e < 0 ? o : o + .2f, over, SLAB);
      if (fine) {  // a rail on the wall, and one in the open below
        m.st = S(0xc49a4a, M_METAL, .35f, 0, .4f);
        const float r = o - e * .08f;
        m.cyl(at(at_(.3f), r, stairY(.3f) + .9f), at(at_(LAND_0), r, mid + .9f), .022f, .022f, 7);
        m.cyl(at(at_(LAND_0), r, mid + .9f), at(at_(LAND_1), r, mid + .9f), .022f, .022f, 7);
        railing(at_(LAND_1), r, mid, at_(FOOT), r, hall, y, .95f);
      }
    }
    m.st = roofOf(q);
    level(-1, std::min(at_(metro::WAY_OPEN), at_(LAND_1)), std::max(at_(metro::WAY_OPEN), at_(LAND_1)), q.o0, q.o1, SLAB, SLAB);
    {
      const float x1 = at_(LAND_1), x2 = at_(end);
      level(-1, std::min(x1, x2), std::max(x1, x2), q.o0, q.o1, d > 0 ? SLAB : over, d > 0 ? over : SLAB);
      m.st = skin;
      across(at_(metro::WAY_OPEN), -d, q.o0, q.o1, SLAB, CURB);
      block(std::min(at_(metro::WAY_OPEN), x1), std::max(at_(metro::WAY_OPEN), x1), q.o0, q.o1, SLAB, 0);
    }
    if (!fine) return;
    lamp(at_(LAND_1 - .5f), w.o, SLAB, y, true, .8f);
  light(at_(FOOT + .2f), w.o, hall + 2.5f, y.light * 1.5f, 7.5f);  // on the risers, for who comes up
    MB n = spot(at_(FOOT + .5f), w.o, hall + 2.28f, false, d > 0 ? -PI / 2 : PI / 2);  // which corner this leads to
    n.st = S(0xb3201c, M_METAL, .5f);
    n.bbox({-1.02f, -.02f, -.04f}, {1.02f, .37f, .04f});
    for (float x : {-.85f, .85f}) n.bbox({x - .015f, .37f, -.015f}, {x + .015f, metro::MEZZ_H - 2.28f - .01f, .015f}, 12);
    for (float e : {-1.f, 1.f}) {
      MB t = e > 0 ? n : spot(at_(FOOT + .5f), w.o, hall + 2.28f, false, d > 0 ? PI / 2 : -PI / 2);
      Kit::decal(t, {-1.01f, 0, .048f}, {2.02f, 0, 0}, {0, .35f, 0}, e > 0 ? Kit::tMtExit[q.way] : Kit::tMtStop[stop].head, .18f);
    }
  }
  // A small house of brick over the stairs, on a pad of its own, for parks without a pavement.
  void headhouse(const metro::WayDef &w, const MetroStyle &y, const MetroArt &art) {
    // A box from u0 to u1 along the stairs, v0 to v1 across them, and the same to bump into.
    auto box = [&](float u0, float u1, float v0, float v1, float y0, float y1, bool solid, int skip = 0) {
      const float p = w.s + w.down * u0, q = w.s + w.down * u1;
      if (w.down < 0) skip = (skip & ~(BACK | AHEAD)) | (skip & BACK ? AHEAD : 0) | (skip & AHEAD ? BACK : 0);
      bar(std::min(p, q), std::max(p, q), w.o + v0, w.o + v1, y0, y1, skip);
      if (solid) block(std::min(p, q), std::max(p, q), w.o + v0, w.o + v1, y0, y1);
    };
    const float U0 = -1.35f, U1 = metro::WAY_OPEN + .62f, V = 1.66f, T = .26f, IN = V - T, H = CURB + 2.95f;
    const float SILL = CURB + 1.05f, HEAD = CURB + 2.35f, W0 = .35f, W1 = metro::WAY_OPEN - .55f, DOOR = 1.02f, LINTEL = CURB + 2.3f;
    const Finish brick = S(0x8a4a34, M_BRICK, .9f), stone = S(0xc2b79c, M_STONE, .8f, 0, .8f), slab = S(0x8f8a7e, M_STONE, .95f, 0, .6f), copper = S(0x5f9a84, M_METAL, .75f, 0, .15f);
    m.st = slab;
    const float open = metro::WAY_OPEN, hw = metro::WAY_HW, P = metro::HOUSE_HW;
    box(metro::HOUSE_0, 0, -P, P, 0, CURB, true, BELOW | AHEAD);
    box(open, metro::HOUSE_1, -P, P, 0, CURB, true, BELOW | BACK);
    for (float e : {-1.f, 1.f}) box(0, open, e < 0 ? -P : hw, e < 0 ? -hw : P, 0, CURB, true, BELOW | BACK | AHEAD | (e < 0 ? RIGHT : LEFT));
    // the walls: a plinth of stone, brick, and a window in each side
    for (float e : {-1.f, 1.f}) {
      auto wall = [&](float u0, float u1, float y0, float y1, bool solid, int skip) { box(u0, u1, e < 0 ? -V : IN, e < 0 ? -IN : V, y0, y1, solid, skip); };
      const float F = .06f;
      m.st = stone;
      box(U0 - F, U1 + F, e < 0 ? -V - F : V, e < 0 ? -V : V + F, CURB, CURB + .5f, false, BELOW | (e < 0 ? RIGHT : LEFT));
      m.st = brick;
      wall(U0, U1, CURB, SILL, true, BELOW | ABOVE);
      wall(U0, W0, SILL, HEAD, true, BELOW | ABOVE);
      wall(W1, U1, SILL, HEAD, true, BELOW | ABOVE);
      wall(U0, U1, HEAD, H, true, BELOW | ABOVE);
      m.st = stone;
      box(W0, W1, e < 0 ? -V - F : IN - F, e < 0 ? -IN + F : V + F, SILL - .0f, SILL + .09f, false);
      box(W0 - .12f, W1 + .12f, e < 0 ? -V - .03f : V, e < 0 ? -V : V + .03f, HEAD, HEAD + .2f, false, e < 0 ? RIGHT : LEFT);
      level(-1, std::min(w.s + w.down * W0, w.s + w.down * W1), std::max(w.s + w.down * W0, w.s + w.down * W1), w.o + (e < 0 ? -V : IN), w.o + (e < 0 ? -IN : V), HEAD, HEAD);
      m.st = S(y.steel, M_METAL, .5f);
      const float mid = e * (V + IN) / 2;
      for (int i = 0; i <= 4; i++) {
        const float u = lerp(W0 + .03f, W1 - .03f, i / 4.f);
        box(u - .025f, u + .025f, mid - .025f, mid + .025f, SILL + .09f, HEAD, false, BELOW | ABOVE);
      }
      for (float v : {SILL + .5f, SILL + .92f}) box(W0, W1, mid - .018f, mid + .018f, v, v + .03f, false, BACK | AHEAD);
      block(std::min(w.s + w.down * W0, w.s + w.down * W1), std::max(w.s + w.down * W0, w.s + w.down * W1), w.o + mid - .03f, w.o + mid + .03f, SILL, HEAD, SF_METAL, true);
    }
    m.st = brick;
    box(U1 - T, U1, -IN, IN, CURB, H, true, BELOW | ABOVE | LEFT | RIGHT);
    for (float e : {-1.f, 1.f}) box(U0, U0 + T, e < 0 ? -IN : DOOR, e < 0 ? -DOOR : IN, CURB, H, true, BELOW | ABOVE | (e < 0 ? LEFT : RIGHT));
    m.st = stone;
    box(U0 - .04f, U0 + T + .01f, -DOOR, DOOR, LINTEL, H, true, ABOVE | LEFT | RIGHT);
    for (float e : {-1.f, 1.f}) box(U0 - .04f, U0, e < 0 ? -DOOR - .2f : DOOR, e < 0 ? -DOOR : DOOR + .2f, CURB, H, false, BELOW | ABOVE);
    // the roof: a cornice, and four slopes of green copper up to a lantern
    const float E = .32f, top = H + .16f;
    m.st = stone;
    box(U0 - E, U1 + E, -V - E, V + E, H, top, true, ABOVE);
    m.st = copper;
    const float c0 = U0 - E - .04f, c1 = U1 + E + .04f, c = V + E + .04f, R = top + 1.15f, r0 = c0 + 1.9f, r1 = c1 - 1.9f, rv = .28f;
    auto p = [&](float u, float v, float h) { return at(w.s + w.down * u, w.o + v, h); };
    box(c0, c1, -c, c, top, top + .07f, false, ABOVE);
    const float t = top + .07f;
    const vec3 ahead = norm(p(1, 0, 0) - p(0, 0, 0)), right = norm(p(0, 1, 0) - p(0, 0, 0)), up{0, 1, 0};
    for (float e : {-1.f, 1.f}) m.quadFacing(p(c0, e * c, t), p(c1, e * c, t), p(r1, e * rv, R), p(r0, e * rv, R), up + right * e);
    m.quadFacing(p(c0, -c, t), p(c0, c, t), p(r0, rv, R), p(r0, -rv, R), up - ahead);
    m.quadFacing(p(c1, -c, t), p(c1, c, t), p(r1, rv, R), p(r1, -rv, R), up + ahead);
    box(r0 - .06f, r1 + .06f, -rv - .06f, rv + .06f, R - .04f, R + .1f, false);
    // globes beside the door, the name over it, and light on the steps
    for (float e : {-1.f, 1.f}) {
      const vec3 g = p(U0 - .24f, e * (DOOR + .36f), CURB + 2.25f), back = p(U0, e * (DOOR + .36f), CURB + 2.02f);
      m.st = S(y.steel, M_METAL, .42f);
      m.cyl(back, {g.x, back.y, g.z}, .03f, .03f, 7);
      m.cyl({g.x, back.y - .04f, g.z}, {g.x, g.y - .13f, g.z}, .05f, .09f, 10);
      m.st = S(0x5cff9a, M_GLOW, .4f, .10f);
      m.ball(g, {.15f, .15f, .15f}, 14, 9);
    }
    for (float e : {-1.f, 1.f}) {
      const bool out = e > 0;
      MB n = spot(w.s + w.down * (out ? U0 - .04f : U0 + T + .01f), w.o, LINTEL + .1f, false, e * w.down > 0 ? PI / 2 : -PI / 2);
      n.st = S(0x141414, M_METAL, .5f);
      n.bbox({-DOOR + .02f, 0, 0}, {DOOR - .02f, .42f, .03f}, 16);
      Kit::decal(n, {-DOOR + .05f, .01f, .036f}, {2 * DOOR - .1f, 0, 0}, {0, .4f, 0}, art.head, .12f);
    }
    MB q = spot(w.s + w.down * 1.6f, w.o, H);
    q.st = S(0x6a5a34, M_METAL, .4f, 0, .7f);
    q.cyl({0, -.3f, 0}, {0, 0, 0}, .014f, .014f, 6, false);
    q.st = S(y.light, M_GLOW, .4f, .32f);
    q.ball({0, -.42f, 0}, {.15f, .15f, .15f}, 14, 9);
    light(w.s + w.down * 1.6f, w.o, H - .65f, y.light * 1.3f, 8.f);
  }
  // ---- the hall: a free aisle on each side where the stairs from the street end, a fence with turnstiles, and the paid part in the middle
  void hall(const Space &q) {
    if (!fine || q.stop < 0) return;
    const MetroStyle &y = *styleOf(q);
    const float f = q.ya, top = f + q.h, mid = (q.s0 + q.s1) / 2;
    const auto wells = metro::lineDefs()[line].form == metro::TUBES ? flights(-metro::WELL_HW, metro::WELL_HW, 2.2f) : std::vector<Rect>();
    for (float e : {-1.f, 1.f}) {
      const float lo = e > 0 ? metro::FARE_O : q.o0, hi = e > 0 ? q.o1 : -metro::FARE_O, wall = e > 0 ? q.o1 : q.o0;
      // What the gates have to stay clear of: the closed part of stairs on this side and the wells of those to the platform.
      std::vector<Rect> busy, gates;
      for (const Space *p : all) {
        if (p->kind == metro::SP_ENTRANCE && p->o1 > lo && p->o0 < hi) {
          const metro::WayDef &w = metro::wayDefs()[p->way];
          const float u0 = w.s + w.down * (LAND_1 - .3f), u1 = w.s + w.down * (FOOT + .1f);
          busy.push_back({std::min(u0, u1), 0, std::max(u0, u1), 1});
        }
        if (p->kind == metro::SP_STAIR && (p->o0 > 0) == (e > 0)) busy.push_back({p->s0 - .5f, 0, p->s1 + .5f, 1});
      }
      for (const metro::Gate &g : metro::gates(q))
        if (g.side == (int)e) gates.push_back({g.s, 0, g.s + metro::GATE_N * metro::GATE_W, 1});
      for (const Rect &g : gates)
        if (mine((g.u0 + g.u1) / 2)) turnstiles(g.u0, metro::GATE_N, e * metro::FARE_O, f, -e, y);
      for (const Rect &r : carve({std::max(q.s0, a), 0, std::min(q.s1, b), 1}, gates)) fence(r.u0 + (r.u0 < q.s0 + .01f ? .026f : r.u0 > a + .01f ? .1f : 0), r.u1 - (r.u1 > q.s1 - .01f ? .026f : r.u1 < b - .01f ? .1f : 0), e * metro::FARE_O, f, y);
      // The clerk sits near the first gate, where people can still walk by.
      std::vector<Rect> full = busy;
      if (!gates.empty()) {
        const float g = (gates[0].u0 + gates[0].u1) / 2;
        float best = 1e9f, where = 0;
        for (float s = q.s0 + 2; s < q.s1 - 2; s += .5f)
          if (const float c = fabsf(fabsf(s - g) - 1.f); c < best && !hits(flights(lo, hi, .2f), s, 2.f)) best = c, where = s;
        if (best < 20) {
          full.push_back({where - 2, 0, where + 2, 1});
          if (mine(where)) booth(where, wall, f, -e, y);
        }
      }
      along(y.side, q.s0, q.s1, mid, wall, -e, f, y, q.stop, [&](float s, float half) { return !hits(full, s, half); });
      for (float s = from(std::max(q.s0, a), BAY) + BAY / 2; s < q.s1 - .6f; s += BAY)
        if (s > q.s0 + .6f && !hits(flights(lo, hi, 0), s, .4f)) lamp(s, e * 9.7f, top - (y.roof == MR_JACK ? .17f : .01f), y, (int)floorf(s / BAY) % 2 == 0);
      for (float s = from(std::max(q.s0, a), BAY); s < std::min(q.s1, b); s += BAY)
        if (s > q.s0 + .8f && s < q.s1 - .8f) column(s, e * 4.1f, f, top + (y.roof == MR_VAULT ? vaultY(4.1f) - .05f : 0), y);
    }
    for (float s = from(std::max(q.s0, a), BAY) + BAY / 2; s < q.s1 - .6f; s += BAY)
      if (s > q.s0 + .6f) lamp(s, 0, y.roof == MR_VAULT ? top + vaultY(0) : top - (y.roof == MR_JACK ? .17f : .01f), y, (int)floorf(s / BAY) % 2 == 0, 1.7f);
    if (y.roof == MR_VAULT || y.roof == MR_COFFER)  // bands of small stones in the floor, along the columns and across from one to the next
      for (float e : {-1.f, 1.f}) {
        const float s0 = std::max(q.s0 + .3f, a), s1 = std::min(q.s1 - .3f, b), o = e * 3.42f;
        m.st = S(y.ground, M_TILE, y.wear, 0, TL_MOSAIC / 8.f);
        level(1, s0, s1, o - .2f, o + .2f, f + .005f, f + .005f);
        m.st = S(y.trim, M_TILE, y.wear, 0, TL_MOSAIC / 8.f);
        for (float t : {-.28f, .28f}) level(1, s0, s1, o + t - .05f, o + t + .05f, f + .005f, f + .005f);
        if (e > 0)
          for (float s = from(s0, BAY * 2); s < s1; s += BAY * 2) level(1, s - .08f, s + .08f, -3.08f, 3.08f, f + .005f, f + .005f);
      }
    const int n = (int)strlen(y.hall);
    float last = -1e9f;
    for (int i = 0; i < n; i++) {
      const float s = roundf((lerp(q.s0, q.s1, (i + .5f) / n)) / BAY) * BAY + BAY / 2;
      if (s - last < .1f) continue;  // a small hall has no room for all
      last = s;
      if (mine(s) && !hits(wells, s, 0)) piece(y.hall[i], s, f, q, y);
    }
  }
  // From one station to the next: lit all the way, with the walls of the station it belongs to, and a sign where it leaves the hall.
  void passage(const Space &q) {
    if (!fine || q.stop < 0) return;
    const MetroStyle &y = *styleOf(q);
    const float f = q.ya, top = f + q.h, mid = (q.s0 + q.s1) / 2, lid = top - (y.roof == MR_JACK ? .17f : .01f);
    for (float s = from(std::max(q.s0, a), BAY) + BAY / 2; s < q.s1 - .6f; s += BAY)
      if (s > q.s0 + .6f) lamp(s, 0, lid, y, (int)floorf(s / BAY) % 2 == 0, 1.3f);
    for (float e : {-1.f, 1.f}) along(y.side, q.s0, q.s1, mid, e > 0 ? q.o1 : q.o0, -e, f, y, q.stop, [&](float s, float half) { return !other(q, s - half, e > 0 ? q.o1 : q.o0) && !other(q, s + half, e > 0 ? q.o1 : q.o0) && !other(q, s, e > 0 ? q.o1 : q.o0); });
    const bool first = fabsf(q.s0 - M.stop[q.stop].s) < fabsf(q.s1 - M.stop[q.stop].s);  // which end is that of its own station
    const float in = first ? q.s0 + .9f : q.s1 - .9f, end = first ? q.s1 : q.s0, d = first ? 1.f : -1.f;
    if (mine(in)) {
      Wreckable one(*this, FIT_SIGN, 0x141414);
      vec4 name{};
      for (size_t i = 0; i < metro::roomDefs().size(); i++)
        if (metro::roomDefs()[i].name == q.name && metro::roomDefs()[i].stop == q.stop) name = Kit::tMtPassage[i];
      for (float to : {-1.f, 1.f}) {  // -1: read by who comes out of the hall
        MB n = spot(in, (q.o0 + q.o1) / 2, top - .64f, false, to * d > 0 ? -PI / 2 : PI / 2);
        n.st = S(0x141414, M_METAL, .5f);
        if (to < 0) {
          n.bbox({-1.35f, -.02f, -.05f}, {1.35f, .42f, .05f});
          for (float x : {-1.1f, 1.1f}) n.bbox({x - .015f, .42f, -.015f}, {x + .015f, .64f, .015f}, 12);
          Kit::decal(n, {-1.28f, 0, .058f}, {2.56f, 0, 0}, {0, .4f, 0}, name, .18f);
        } else Kit::decal(n, {-1.f, 0, .058f}, {2.f, 0, 0}, {0, .4f, 0}, Kit::tMtWayOut, .18f);
      }
    }
    // The line at the other end may not be there yet: a hoarding of plywood, until it is.
    for (const Space *p : all)
      if (p != &q && fabsf(p->ya - q.ya) < .1f && p->holds(end + d * .6f, (q.o0 + q.o1) / 2)) return;
    if (M.find(M.world(line, end + d * .6f, (q.o0 + q.o1) / 2, f + 1), 0, .1f, .1f, true) || !mine(end - d * .2f)) return;
    MB n = spot(end - d * .2f, (q.o0 + q.o1) / 2, f, false, d > 0 ? PI / 2 : -PI / 2);
    const float w = (q.o1 - q.o0) / 2;
    for (int i = 0; i < 4; i++) {
      n.st = S(i & 1 ? 0x3c6a4c : 0x35614a, M_WOOD, .85f);
      n.bbox({-w + .02f + i * w / 2, 0, -.02f}, {-w + (i + 1) * w / 2 - .01f, 2.44f, .02f}, 4);
    }
    n.st = S(0x8a6a44, M_WOOD, .9f);
    for (float v : {.25f, 2.2f}) n.bbox({-w + .02f, v, .02f}, {w - .02f, v + .09f, .06f}, 16);
    Kit::decal(n, {-.8f, 1.2f, .026f}, {1.6f, 0, 0}, {0, .64f, 0}, Kit::tMtSoon);
    for (float e : {-1.f, 1.f}) Kit::decal(n, {e * 1.75f - .3f, 1.05f, .026f}, {.6f, 0, 0}, {0, .83f, 0}, Kit::tPosters[e > 0 ? 3 : 8]);
    lump(n, {-w, 0, -.15f}, {w, 2.44f, .06f}, SF_WOOD, false);
  }
  // ---- the things worth a look in the middle of a hall: see MetroStyle::hall
  void piece(char c, float s, float f, const Space &q, const MetroStyle &y) {
    const MetroArt &art = Kit::tMtStop[q.stop];
    Wreckable one(*this, c == 'V' || c == 'N' ? FIT_BOOTH : c == 'I' ? FIT_MACHINE : FIT_STAND, c == 'B' ? y.dado.col : c == 'K' ? 0xb8a888 : c == 'V' ? 0xd8d4e4 : 0x8a6a44);
    one.keep = c == 'R';
    MB p = spot(s, 0, f);
    Rng r((uint32_t)(s * 3) + (uint32_t)c);
    switch (c) {
      case 'R': {  // the emblem of the station in the floor, as wide as the hall, inside rings of stone
        for (int i = 0; i < 3; i++) {
          static const float rad[] = {2.9f, 2.5f, 2.35f};
          p.st = S(i == 1 ? y.trim : y.ground, M_TILE, y.wear, 0, TL_MOSAIC / 8.f);
          const float v = .010f + .005f * i;
          for (int j = 0; j < 32; j++) {
            const float t0 = TAU * j / 32, t1 = TAU * (j + 1) / 32, in = i < 2 ? rad[i + 1] - .02f : 0;
            p.quad({cosf(t1) * rad[i], v, sinf(t1) * rad[i]}, {cosf(t0) * rad[i], v, sinf(t0) * rad[i]}, {cosf(t0) * in, v, sinf(t0) * in}, {cosf(t1) * in, v, sinf(t1) * in});
          }
        }
        Kit::decal(p, {-1.9f, .026f, 1.9f}, {3.8f, 0, 0}, {0, 0, -3.8f}, art.badge);
        break;
      }
      case 'N': {  // papers, sweets and cigarettes under a striped roof
        p.st = S(y.steel, M_METAL, .45f);
        p.bbox({-1.6f, 0, -.9f}, {1.6f, .95f, .9f}, 4);
        for (float x : {-1.6f, 1.54f})
          for (float z : {-.9f, .84f}) p.bbox({x, .95f, z}, {x + .06f, 2.3f, z + .06f}, 12);
        p.bbox({-1.75f, 2.3f, -1.15f}, {1.75f, 2.4f, 1.15f});
        for (float e : {-1.f, 1.f}) {
          MB t = spot(s, 0, f, e < 0);
          Kit::decal(t, {-1.5f, 1.93f, .93f}, {3, 0, 0}, {0, .36f, 0}, Kit::tMtNews, .2f);
          for (int i = 0; i < 7; i++) {
            t.st = S(0xe8e2d2, M_PLAIN, .8f);
            t.bbox({-1.5f + i * .44f, .95f, .5f}, {-1.14f + i * .44f, 1.02f + .03f * (i % 3), .86f}, 4);
            Kit::decal(t, {-1.5f + i * .44f, .55f, .906f}, {.36f, 0, 0}, {0, .36f, 0}, Kit::tNews[i & 3]);
          }
          for (int i = 0; i < 20; i++) {
            t.st = S(vec3{r.r(.3f, .9f), r.r(.2f, .8f), r.r(.15f, .7f)}, M_PLAIN, .5f);
            t.bbox({-1.45f + (i % 10) * .29f, 1.25f + (i / 10) * .3f, .05f}, {-1.21f + (i % 10) * .29f, 1.45f + (i / 10) * .3f, .16f}, 16);
          }
          t.st = S(0x6a5238, M_WOOD, .7f);
          for (float v : {1.21f, 1.51f}) t.bbox({-1.5f, v, .0f}, {1.5f, v + .03f, .2f}, 16);
        }
        p.st = S(0xffe8c0, M_GLOW, .4f, .5f);
        p.bbox({-1.2f, 2.26f, -.05f}, {1.2f, 2.3f, .05f}, 8);
        lump(p, {-1.65f, 0, -.95f}, {1.65f, 2.4f, .95f}, SF_METAL, false);
        light(s, 0, f + 2.0f, vec3{1.1f, .88f, .6f}, 5);
        break;
      }
      case 'I': {  // where am I, and how do I get away: the maps on both sides of a stand
        p.st = S(y.steel, M_METAL, .45f);
        for (float x : {-.78f, .78f}) {
          p.cyl({x, -.03f, 0}, {x, 2.78f, 0}, .045f, .045f, 10);
          p.cyl({x, -.03f, 0}, {x, .05f, 0}, .16f, .11f, 12);
        }
        p.bbox({-.735f, .5f, -.05f}, {.735f, 2.72f, .05f});
        p.st = S(y.trim, M_METAL, .4f, 0, .5f);
        p.bbox({-1.36f, 2.78f, -.08f}, {1.36f, 3.14f, .08f});
        for (float e : {-1.f, 1.f}) {
          MB t = spot(s, 0, f, e < 0);
          netMap(t, {-.675f, .54f, .058f}, 1.35f, q.stop);
          lineMap(t, {-1.32f, 2.795f, .088f}, 2.64f, q.stop);
        }
        lump(p, {-.82f, 0, -.07f}, {.82f, 2.78f, .07f}, SF_METAL, false);
        for (float e : {-1.f, 1.f}) light(s, e * 1.3f, f + 2.5f, vec3{1.f, .95f, .85f} * .6f, 3.4f);
        break;
      }
      case 'K':  // a round column for posters under a cap
        p.st = S(y.steel, M_METAL, .5f);
        p.cyl({0, -.03f, 0}, {0, .3f, 0}, .68f, .62f, 20, false);
        p.cyl({0, 2.26f, 0}, {0, 2.34f, 0}, .6f, .74f, 20, false);
        p.cyl({0, 2.34f, 0}, {0, 2.42f, 0}, .74f, .74f, 20, false);
        p.cyl({0, 2.42f, 0}, {0, 2.62f, 0}, .74f, .02f, 20, false);
        p.st = S(0xb8a888, M_PLAIN, .9f);
        p.cyl({0, .3f, 0}, {0, 2.3f, 0}, .6f, .6f, 20, false);
        for (int i = 0; i < 12; i++) {
          MB t = spot(s, 0, f, false, TAU * (i % 6) / 6 + (i / 6) * .5f);
          const float w = .55f, v = .42f + (i / 6) * .93f;
          Kit::decal(t, {-w / 2, v, .642f}, {w, 0, 0}, {0, .84f, 0}, Kit::tPosters[(i * 5 + (int)s) % 12]);
        }
        p.st = S(y.trim, M_METAL, .4f, 0, .5f);
        p.ball({0, 2.66f, 0}, {.09f, .09f, .09f}, 10, 7);
        k.solid(SOL_CYL, at(s, 0, 0), {.68f, 0, .68f}, 0, f, f + 2.5f, f + 2.5f, SF_METAL);
        break;
      case 'B':  // a bench all round a pier
        p.st = tile(y.dado, y.wear);
        p.bbox({-.3f, .5f, -.3f}, {.3f, 1.1f, .3f}, 4);
        p.st = S(y.trim, M_STONE, .6f, 0, 1);
        p.bbox({-.36f, 1.1f, -.36f}, {.36f, 1.16f, .36f});
        p.st = S(0x8a5a30, M_WOOD, .5f);
        for (float e : {-1.f, 1.f}) {
          p.bbox({-1.1f, .42f, e > 0 ? .55f : -1.1f}, {1.1f, .48f, e > 0 ? 1.1f : -.55f});
          p.bbox({e > 0 ? .55f : -1.1f, .42f, -.55f}, {e > 0 ? 1.1f : -.55f, .48f, .55f});
        }
        p.st = tile(y.dado, y.wear);
        p.bbox({-.55f, 0, -.55f}, {.55f, .47f, .55f}, 4);
        p.st = S(0x35602c, M_LEAF, .9f, 0, .5f);
        Kit::foliage(p, {0, 1.5f, 0}, {.4f, .4f, .4f}, 60, r, .2f);
        for (float e : {-1.f, 1.f}) k.rail({xform(p.X, {-1.1f, .49f, e * 1.1f}), xform(p.X, {1.1f, .49f, e * 1.1f})}, SF_WOOD, "Station Bench");
        lump(p, {-1.1f, 0, -1.1f}, {1.1f, .48f, 1.1f}, SF_WOOD);
        lump(p, {-.36f, .48f, -.36f}, {.36f, 1.16f, .36f}, SF_CONCRETE);
        break;
      case 'F':  // buckets of flowers on steps
        for (int i = 0; i < 3; i++) {
          p.st = S(0x4a6a48, M_WOOD, .7f);
          p.bbox({-1.3f, 0, -.7f + i * .4f}, {1.3f, .75f - i * .22f, -.3f + i * .4f}, 4);
          for (int j = 0; j < 6; j++) {
            const vec3 c0{-1.1f + j * .44f, .75f - i * .22f, -.5f + i * .4f};
            p.st = S(0x9aa2a4, M_METAL, .45f, 0, .25f);
            p.cyl(c0, c0 + vec3{0, .26f, 0}, .12f, .15f, 10, false);
            for (int l = 0; l < 9; l++) {
              const float t = l * 2.4f, w = .03f * l * .5f;
              p.st = S(vec3{.85f + .1f * r.f(), j % 3 == 0 ? .2f : j % 3 == 1 ? .75f : .85f, j % 3 == 0 ? .25f : j % 3 == 1 ? .2f : .85f}, M_PLAIN, .8f);
              p.ball(c0 + vec3{cosf(t) * w, .36f + .05f * r.f(), sinf(t) * w}, {.045f, .04f, .045f}, 6, 4);
            }
          }
        }
        for (float x : {-1.28f, 1.24f}) {
          p.st = S(y.steel, M_METAL, .5f);
          p.bbox({x, 0, -.74f}, {x + .04f, 2.3f, -.7f}, 4);
        }
        p.bbox({-1.3f, 1.95f, -.76f}, {1.3f, 2.35f, -.74f});
        Kit::decal(p, {-1.28f, 1.97f, -.734f}, {2.56f, 0, 0}, {0, .36f, 0}, Kit::tMtFlower, .1f);
        lump(p, {-1.3f, 0, -.76f}, {1.3f, .8f, .5f}, SF_WOOD);
        break;
      case 'H':  // two high chairs on a plinth with brass rests for the shoes
        p.st = S(0x5a3a20, M_WOOD, .5f);
        p.bbox({-1.2f, 0, -.7f}, {1.2f, .42f, .5f}, 4);
        for (float x : {-.58f, .58f}) {
          p.st = S(0x6a1f22, M_CLOTH, .5f);
          p.bbox({x - .3f, .78f, -.45f}, {x + .3f, .9f, .1f});
          p.bbox({x - .3f, .9f, -.52f}, {x + .3f, 1.55f, -.42f});
          p.st = S(0x3c2414, M_WOOD, .5f);
          p.bbox({x - .34f, .42f, -.5f}, {x + .34f, .78f, .08f}, 4);
          for (float e : {-.34f, .28f}) p.bbox({x + e, .9f, -.5f}, {x + e + .06f, 1.1f, .08f});
          p.st = S(0xb08d48, M_METAL, .25f, 0, .95f);
          for (float e : {-.12f, .12f}) {
            p.cyl({x + e, .42f, .36f}, {x + e, .6f, .36f}, .02f, .02f, 6, false);
            p.box({x + e, .61f, .36f}, {.05f, .015f, .13f});
          }
        }
        p.st = S(0x3a2414, M_WOOD, .6f);
        p.bbox({-.75f, 1.85f, -.66f}, {.75f, 2.4f, -.62f});
        for (float x : {-.7f, .66f}) p.bbox({x, .42f, -.66f}, {x + .04f, 1.85f, -.62f}, 12);
        Kit::decal(p, {-.73f, 1.86f, -.612f}, {1.46f, 0, 0}, {0, .53f, 0}, Kit::tMtShine, .08f);
        lump(p, {-1.2f, 0, -.7f}, {1.2f, .42f, .5f}, SF_WOOD);
        lump(p, {-1.0f, .42f, -.55f}, {1.0f, 1.55f, .1f}, SF_WOOD);
        break;
      case 'V':  // the photo booth: curtain, stool, a strip of samples
        p.st = S(0xd8d4e4, M_PLAIN, .4f);
        p.bbox({-.95f, 0, -.4f}, {-.25f, 2.0f, .4f}, 4);
        p.bbox({.85f, 0, -.4f}, {.95f, 2.0f, .4f}, 4);
        p.bbox({-.25f, 0, -.4f}, {.85f, 2.0f, -.34f}, 4);
        p.bbox({-.25f, .0f, -.34f}, {.85f, .05f, .4f}, 4);
        p.bbox({-1.f, 2.0f, -.45f}, {1.f, 2.1f, .45f});
        p.st = S(0xb02a80, M_CLOTH, .9f);
        Kit::patch(p, 24, 1, [](float u, float v) { return vec3{lerp(.1f, .84f, u), lerp(.7f, 1.98f, v), .36f + .03f * sinf(u * 40)}; });
        p.st = S(0x2c2c30, M_RUBBER, .6f);
        p.cyl({.35f, .05f, 0}, {.35f, .5f, 0}, .03f, .03f, 6, false);
        p.cyl({.35f, .5f, 0}, {.35f, .56f, 0}, .17f, .17f, 12);
        Kit::decal(p, {-.9f, 1.45f, .408f}, {.6f, 0, 0}, {0, .225f, 0}, Kit::tMtPhoto, .3f);
        for (int i = 0; i < 2; i++) Kit::decal(p, {-.82f + i * .26f, .75f, .408f}, {.2f, 0, 0}, {0, .55f, 0}, Kit::tPosters[3 + i * 4]);
        lump(p, {-.95f, 0, -.4f}, {.95f, 2.1f, .4f}, SF_METAL, false);
        light(s, .2f, f + 1.8f, vec3{.9f, .8f, 1.f} * .8f, 3.5f);
        break;
      default: break;
    }
  }
  // ---- behind the scenes
  void wallLamp(float s, float o, float to, float y, vec3 col, float r) {
    if (!mine(s)) return;
    MB q = spot(s, o, y, to < 0);
    q.st = S(0x50524e, M_METAL, .6f);
    q.cyl({0, 0, 0}, {0, 0, .07f}, .11f, .11f, 10);
    q.st = S(col * .8f, M_GLOW, .4f, .55f);
    q.ball({0, 0, .1f}, {.085f, .085f, .09f}, 9, 6);
    q.st = S(0x50524e, M_METAL, .6f);
    for (float x : {-.045f, .045f}) q.bbox({x - .006f, -.1f, .19f}, {x + .006f, .1f, .2f});
    light(s, o + to * .6f, y - .1f, col, r);
  }
  void gallery(const Space &q) {
    const float s0 = std::max(q.s0, a), s1 = std::min(q.s1, b);
    if (!fine || s1 <= s0) return;
    if (q.ya != q.yb) {  // the few steps up beside a station lie on the slope
      if (mine((q.s0 + q.s1) / 2)) steps(q.s0, q.s1, q.o0, q.o1, q.ya, q.yb, std::min(q.ya, q.yb), plain(0x77736a), plain(0x77736a), 0xd8a61c, false);
      return;
    }
    const float y = q.ya, top = y + q.h;
    for (float s = from(s0, 9) + 2; s < s1; s += 9) wallLamp(s, q.o1, -1, y + 2.05f, {1.05f, .84f, .55f}, 7.5f);
    const auto c = cuts(s0, s1);
    for (size_t i = 1; i < c.size(); i++) {
      static const struct {
        float o, v, r;
        unsigned c;
      } pipe[] = {{.22f, .2f, .09f, 0x7a2c22}, {.45f, .16f, .06f, 0x3c6a4c}, {.62f, .14f, .045f, 0x9a9c98}, {.76f, .14f, .045f, 0x9a9c98}};
      for (auto &p : pipe) {
        m.st = S(p.c, M_METAL, .5f);
        m.cyl(at(c[i - 1], q.o0 + p.o, top - p.v), at(c[i], q.o0 + p.o, top - p.v), p.r, p.r, 8, false);
      }
      m.st = S(0x5a5e5a, M_METAL, .6f);  // a tray of cables
      bar(c[i - 1], c[i], q.o1 - .5f, q.o1 - .1f, top - .3f, top - .27f, BACK | AHEAD);
      for (int j = 0; j < 4; j++) {
        m.st = S(j == 1 ? 0x8a3a20 : 0x1d1e20, M_RUBBER, .8f);
        bar(c[i - 1], c[i], q.o1 - .47f + j * .09f, q.o1 - .41f + j * .09f, top - .27f, top - .21f - j * .012f, BELOW | BACK | AHEAD);
      }
    }
    m.st = S(0x6a6d68, M_METAL, .6f);
    for (float s = from(s0, 3); s < s1; s += 3) {
      bar(s - .02f, s + .02f, q.o0 + .1f, q.o0 + .86f, top - .33f, top - .3f);
      for (float o : {q.o0 + .1f, q.o0 + .84f}) bar(s - .01f, s + .01f, o, o + .02f, top - .3f, top, BELOW | ABOVE);
      for (float o : {q.o1 - .5f, q.o1 - .12f}) bar(s - .01f, s + .01f, o, o + .02f, top - .3f, top, BELOW | ABOVE);
    }
    Rng r((uint32_t)(s0 * 3 + 5));
    for (float s = from(s0, 18) + 7; s < s1; s += 18) {  // what somebody has left here
      if (!mine(s)) continue;
      bool clear = true;
      for (const Space *p : all) clear &= p->kind != metro::SP_ADIT || s + 1.4f < p->s0 || s - 1.4f > p->s1;
      if (!clear) continue;
      MB p = spot(s, q.o1, y, true);
      switch (r.i(5)) {
        case 0:  // a row of lockers
          for (int i = 0; i < 4; i++) {
            p.st = S(i == 2 ? 0x7a7a5a : 0x5a6a70, M_METAL, .5f);
            p.bbox({-.8f + i * .4f, 0, 0}, {-.42f + i * .4f, 1.8f, .4f}, 16 | 4);
          }
          lump(p, {-.8f, 0, 0}, {.8f, 1.8f, .4f});
          break;
        case 1:  // spare rails and sleepers
          for (int i = 0; i < 4; i++) {
            p.st = S(0x2f2923, M_WOOD, .95f);
            p.bbox({-1.3f, (i / 2) * .18f, .08f + (i % 2) * .28f}, {1.3f, .17f + (i / 2) * .18f, .32f + (i % 2) * .28f}, 4);
          }
          lump(p, {-1.3f, 0, .08f}, {1.3f, .35f, .6f}, SF_WOOD);
          break;
        case 2:  // a fuse box with its warning
          p.st = S(0x6a7278, M_METAL, .5f);
          p.bbox({-.4f, .9f, 0}, {.4f, 1.8f, .22f}, 16);
          Kit::decal(p, {-.2f, 1.15f, .226f}, {.4f, 0, 0}, {0, .4f, 0}, Kit::tMtVolt);
          lump(p, {-.4f, .9f, 0}, {.4f, 1.8f, .22f});
          break;
        case 3: k.prop(PR_CRATES, xform(p.X, {0, 0, .4f}), yaw(s)); break;
        default: Kit::decal(p, {-.9f, .9f, .012f}, {1.8f, 0, 0}, {0, .75f, 0}, Kit::tTags[r.i(8)]); break;
      }
    }
  }
  void hatch(const Space &q) {  // the emergency exit: a ladder in a shaft up to a lid in the pavement
    if (!fine || !mine((q.s0 + q.s1) / 2)) return;
    const float foot = std::min(q.ya, q.yb) + metro::GAL_H, mid = (q.s0 + q.s1) / 2;
    m.st = S(0x8f8a7e, M_BRICK, .9f);
    for (float e : {-1.f, 1.f}) {
      side(e < 0 ? q.o0 : q.o1, -e, q.s0, q.s1, foot, -.3f);
      across(e < 0 ? q.s0 : q.s1, -e, q.o0, q.o1, foot, -.3f);
    }
    m.st = S(0x50524e, M_METAL, .6f);
    level(-1, q.s0, q.s1, q.o0, q.o1, -.3f, -.3f);
    MB p = spot(q.s0, (q.o0 + q.o1) / 2, foot - metro::GAL_H, false, -PI / 2);
    p.st = S(0xa0822a, M_METAL, .5f);
    const float H = -.5f - (foot - metro::GAL_H);
    for (float x : {-.24f, .24f}) p.cyl({x, .2f, .18f}, {x, H, .18f}, .02f, .02f, 6);
    for (float v = .4f; v < H; v += .3f) p.cyl({-.24f, v, .18f}, {.24f, v, .18f}, .012f, .012f, 5, false);
    MB n = spot(mid, q.o1 + .5f < metro::GAL_1 ? metro::GAL_1 : q.o1, foot - metro::GAL_H + 1.7f, true);
    Kit::decal(n, {-.6f, 0, .02f}, {1.2f, 0, 0}, {0, .3f, 0}, Kit::tMtExitUp, .3f);
    light(mid, (q.o0 + q.o1) / 2, foot + 3, vec3{1.f, .35f, .25f} * .9f, 7);
  }
  void plant(const Space &q) {
    const float mid = (q.s0 + q.s1) / 2, hl = (q.s1 - q.s0) / 2, y = q.ya;
    if (!fine || !mine(mid)) return;
    const bool left = q.o0 < 0;  // its door is towards the line
    const float back = left ? q.o0 : q.o1, D = q.o1 - q.o0;
    MB p = spot(mid, back, y, !left);  // z runs from the back wall to the door
    Rng r((uint32_t)(mid * 5));
    const vec3 cool{1.5f, 1.66f, 1.42f}, warm{1.9f, 1.5f, 1.f};
    auto tube = [&](float x, float z) {
      p.st = S(0x8c8e8c, M_METAL, .6f);
      p.bbox({x - .65f, q.h - .1f, z - .07f}, {x + .65f, q.h - .01f, z + .07f}, 8);
      p.st = S(vec3{.9f, 1.f, .92f}, M_GLOW, .4f, .7f);
      for (float e : {-.035f, .035f}) p.cyl({x - .6f, q.h - .125f, z + e}, {x + .6f, q.h - .125f, z + e}, .02f, .02f, 6);
    };
    switch (q.kind) {
      case metro::SP_FAN: {  // two fans as high as a man push the air up to the grating
        for (float x : {-hl * .5f, hl * .5f}) {
          p.st = S(0x5c6a64, M_METAL, .5f);
          Kit::lathe(p, {x, 1.75f, .1f}, {0, 0, 1}, {{1.55f, 0}, {1.55f, .05f}, {1.35f, .1f}, {1.32f, 1.2f}, {1.32f, 1.2f}, {1.45f, 1.35f}, {1.45f, 1.35f}, {1.25f, 1.35f}, {1.25f, 1.35f}, {1.25f, .3f}}, 24);
          p.st = S(0x0c0d0e, M_PLAIN, .9f);
          p.cyl({x, 1.75f, .25f}, {x, 1.75f, .3f}, 1.26f, 1.26f, 24);
          p.st = S(0x9aa0a0, M_METAL, .4f, 0, .6f);
          p.cyl({x, 1.75f, .6f}, {x, 1.75f, 1.05f}, .28f, .2f, 14);
          for (int i = 0; i < 8; i++) {
            const float t = TAU * i / 8 + .2f, c = cosf(t), n = sinf(t);
            p.quad({x + c * .25f - n * .05f, 1.75f + n * .25f + c * .05f, .75f}, {x + c * 1.2f - n * .2f, 1.75f + n * 1.2f + c * .2f, .7f}, {x + c * 1.2f + n * .2f, 1.75f + n * 1.2f - c * .2f, .95f}, {x + c * .25f + n * .05f, 1.75f + n * .25f - c * .05f, .9f});
          }
          p.st = S(0xa0822a, M_METAL, .5f);
          for (int i = 1; i < 4; i++) p.cyl({x - 1.3f * sqrtf(1 - .0625f * i * i * .9f), .85f + i * .45f, 1.38f}, {x + 1.3f * sqrtf(1 - .0625f * i * i * .9f), .85f + i * .45f, 1.38f}, .012f, .012f, 5, false);
          lump(p, {x - 1.45f, 0, 0}, {x + 1.45f, 3.2f, 1.45f}, SF_METAL, false);
        }
        p.st = S(0x6a7278, M_METAL, .5f);
        p.bbox({-.4f, .6f, 0}, {.4f, 1.9f, .25f}, 16);
        Kit::decal(p, {-.2f, 1.2f, .256f}, {.4f, 0, 0}, {0, .4f, 0}, Kit::tMtVolt);
        lump(p, {-.4f, .6f, 0}, {.4f, 1.9f, .25f});
        p.st = S(0x2c3030, M_METAL, .7f);
        for (float x = -hl + .3f; x < hl - .2f; x += .3f) p.bbox({x - .02f, q.h - .1f, 1.6f}, {x + .02f, q.h - .02f, D - .5f}, 8);
        break;
      }
      case metro::SP_PUMP: {
        p.st = S(0x0e1414, M_PLAIN, .2f);
        p.bbox({-hl + .6f, .004f, .5f}, {-.4f, .01f, 2.9f}, 4 | 51);
        p.st = S(0x8a8c84, M_METAL, .6f, 0, .3f);
        for (float x = -hl + .6f; x < -.35f; x += .12f) p.bbox({x, .01f, .5f}, {x + .02f, .05f, 2.9f}, 4);
        for (float x : {.6f, 2.1f}) {
          p.st = S(0x2c5a8c, M_METAL, .5f);
          p.cyl({x, .1f, 1.3f}, {x, .8f, 1.3f}, .36f, .36f, 16);
          p.cyl({x, .8f, 1.3f}, {x, 1.3f, 1.3f}, .2f, .2f, 12);
          p.st = S(0x7a7e7a, M_METAL, .5f, 0, .4f);
          p.cyl({x, .35f, 1.3f}, {x, .35f, .3f}, .13f, .13f, 12, false);
          p.cyl({x, .35f, .3f}, {x, q.h, .3f}, .13f, .13f, 12, false);
          p.cyl({x, 1.5f, .3f}, {x, 1.58f, .3f}, .22f, .22f, 12);
          p.st = S(0xb3201c, M_METAL, .5f);
          Kit::lathe(p, {x, 1.75f, .52f}, {0, 0, 1}, {{.18f, 0}, {.21f, .02f}, {.18f, .04f}, {.15f, .02f}, {.18f, 0}}, 16);
          p.cyl({x, 1.75f, .4f}, {x, 1.75f, .54f}, .02f, .02f, 6);
          lump(p, {x - .36f, 0, .2f}, {x + .36f, 1.3f, 1.66f});
          lump(p, {x - .2f, 1.3f, .1f}, {x + .2f, q.h, .56f});
        }
        break;
      }
      case metro::SP_POWER:
      case metro::SP_SIGNAL: {
        const bool sig = q.kind == metro::SP_SIGNAL;
        for (float x = -hl + .5f; x < hl - .7f; x += .84f) {
          p.st = S(sig ? 0x5a6a5c : 0x7a8488, M_METAL, .45f);
          p.bbox({x, 0, .08f}, {x + .8f, 2.1f, .7f}, 4);
          p.st = S(0x24282a, M_METAL, .5f);
          for (int i = 0; i < 4; i++) p.bbox({x + .1f, .25f + i * .08f, .7f}, {x + .7f, .28f + i * .08f, .712f}, 16);
          for (int i = 0; i < (sig ? 12 : 3); i++) {
            p.st = S(r.chance(.6f) ? 0x40ff80 : 0xff5030, M_GLOW, .4f, .5f);
            p.box({x + .16f + (i % 4) * .16f, 1.85f - (i / 4) * .14f, .707f}, {.018f, .018f, .008f}, 16);
          }
          if (!sig && r.chance(.4f)) Kit::decal(p, {x + .22f, 1.0f, .706f}, {.36f, 0, 0}, {0, .36f, 0}, Kit::tMtVolt);
        }
        lump(p, {-hl + .5f, 0, .08f}, {hl - .3f, 2.1f, .7f}, SF_METAL, false);
        p.st = S(0x1a1a1a, M_RUBBER, .9f);
        p.bbox({-hl + .5f, .0f, .8f}, {hl - .5f, .012f, std::min(1.7f, D - .3f)}, 4);
        break;
      }
      case metro::SP_STAFF: {
        for (int i = 0; i < 6; i++) {
          p.st = S(i == 3 ? 0x8a7a4a : 0x4f6a78, M_METAL, .5f);
          p.bbox({-hl + .3f + i * .42f, 0, 0}, {-hl + .7f + i * .42f, 1.85f, .45f}, 16 | 4);
          p.st = S(0x24282a, M_METAL, .5f);
          for (float v : {1.6f, 1.66f}) p.bbox({-hl + .4f + i * .42f, v, .45f}, {-hl + .6f + i * .42f, v + .02f, .456f}, 16);
        }
        lump(p, {-hl + .3f, 0, 0}, {-hl + 2.82f, 1.85f, .45f});
        const vec3 c = xform(p.X, {1.3f, 0, 1.0f});
        k.prop(PR_CAFE_TABLE, c, 0);
        k.prop(PR_CHAIR, xform(p.X, {.55f, 0, 1.0f}), yaw(mid));
        k.prop(PR_CHAIR, xform(p.X, {2.05f, 0, 1.0f}), yaw(mid) + PI);
        p.st = S(0xd8d4c8, M_PLAIN, .5f);
        p.bbox({hl - 1.4f, 0, 0}, {hl - .3f, .9f, .5f}, 16 | 4);
        lump(p, {hl - 1.4f, 0, 0}, {hl - .3f, .9f, .5f});
        p.st = S(0x1c1c1e, M_PLAIN, .4f);
        p.bbox({hl - 1.2f, .9f, .08f}, {hl - .95f, 1.25f, .36f}, 4);
        p.st = S(0x3a2414, M_PLAIN, .2f);
        p.cyl({hl - 1.07f, .92f, .44f}, {hl - 1.07f, 1.06f, .44f}, .07f, .06f, 10);
        Kit::decal(p, {.2f, 1.2f, .012f}, {.62f, 0, 0}, {0, 1.0f, 0}, metroMaps.net);
        Kit::decal(p, {1.1f, 1.4f, .012f}, {.5f, 0, 0}, {0, .7f, 0}, Kit::tPosters[10]);
        break;
      }
      case metro::SP_STORE: shop(p, hl, r); break;
      default:
        for (int i = 0; i < 3; i++) k.prop(PR_CRATES, xform(p.X, {-hl + 1 + i * 1.3f, 0, .6f}), yaw(mid) + i);
        break;
    }
    const int lit = std::max(1, (int)roundf(hl / 3)), tubes = lit * 2;  // a light for every 6 m, two lamps to each
    for (int i = 0; i < tubes; i++) tube(-hl + 2 * hl * (i + .5f) / tubes, D * .55f);
    for (int i = 0; i < lit; i++) light(q.s0 + 2 * hl * (i + .5f) / lit, (q.o0 + q.o1) / 2, y + q.h - .4f, q.kind == metro::SP_STAFF ? warm : cool, 8);
    // its name beside the door, inside and out
    for (const Space *d : all)
      if (d->kind == metro::SP_ADIT && d->s0 > q.s0 - .1f && d->s1 < q.s1 + .1f && (left ? fabsf(d->o0 - q.o1) < .05f : fabsf(d->o1 - q.o0) < .05f)) {
        const float o = left ? d->o1 : d->o0, to = left ? 1.f : -1.f;
        picture(o, to, (d->s0 + d->s1) / 2 + (left ? 1.1f : -1.1f) * 1.f, d->ya + 1.5f, .8f, .2f, Kit::tMtRoom[q.kind], .016f, .05f);
      }
  }
  // The repair shop: benches, a lathe, a pillar drill, a motor on trestles. z from the back wall into the room.
  void shop(MB &p, float hl, Rng &r) {
    for (float x0 = -hl + .6f; x0 < hl - 4; x0 += 9.2f) {
      p.st = S(0x6b4f34, M_WOOD, .8f);  // a bench with drawers, tools on a board over it
      p.bbox({x0, .84f, .04f}, {x0 + 3.6f, .92f, .78f});
      p.st = S(0x4a5a50, M_METAL, .5f);
      for (float x : {x0 + .05f, x0 + 2.75f}) p.bbox({x, 0, .08f}, {x + .8f, .84f, .7f}, 4 | 8);
      p.st = S(0x24282a, M_METAL, .5f);
      for (float x : {x0 + .05f, x0 + 2.75f})
        for (int i = 0; i < 3; i++) p.bbox({x + .25f, .2f + i * .26f, .7f}, {x + .55f, .23f + i * .26f, .72f}, 16);
      p.st = S(0x7a6a4a, M_WOOD, .9f);
      p.bbox({x0 + .1f, 1.15f, 0}, {x0 + 3.5f, 2.15f, .03f}, 16);
      for (int i = 0; i < 15; i++) {
        const float x = x0 + .25f + i * .22f, h = r.r(.18f, .5f);
        p.st = S(i % 4 == 1 ? 0xa03020u : 0x9aa0a4u, M_METAL, .4f, 0, .5f);
        p.bbox({x - .015f, 2.02f - h, .03f}, {x + .015f, 2.02f, .05f}, 16);
        p.bbox({x - .05f, 2.02f - h - .06f, .03f}, {x + .05f, 2.02f - h, .06f}, 16);
      }
      p.st = S(0x2c5a8c, M_METAL, .5f);  // the vice
      p.bbox({x0 + 1.55f, .92f, .5f}, {x0 + 1.8f, 1.08f, .74f}, 4);
      p.bbox({x0 + 1.5f, 1.08f, .46f}, {x0 + 1.85f, 1.17f, .58f});
      p.bbox({x0 + 1.5f, 1.08f, .66f}, {x0 + 1.85f, 1.17f, .76f});
      lump(p, {x0, 0, .04f}, {x0 + 3.6f, .92f, .78f}, SF_WOOD);
      const int kind = (int)roundf((x0 + hl) / 9.2f) % 3;
      const float x = x0 + 5.6f;
      if (kind == 0) {  // a lathe for wheelsets
        p.st = S(0x3f6a52, M_METAL, .5f);
        p.bbox({x - 1.3f, 0, .15f}, {x - .5f, 1.35f, .85f}, 4);
        p.bbox({x - .5f, 0, .25f}, {x + 1.5f, .7f, .75f}, 4);
        p.bbox({x + 1.05f, .7f, .28f}, {x + 1.45f, 1.25f, .72f}, 4);
        p.st = S(0xa8adb0, M_METAL, .3f, 0, .6f);
        p.cyl({x - .5f, 1.0f, .5f}, {x - .3f, 1.0f, .5f}, .3f, .3f, 16);
        p.cyl({x - .3f, 1.0f, .5f}, {x + 1.05f, 1.0f, .5f}, .08f, .08f, 10, false);
        p.cyl({x + .2f, 1.0f, .5f}, {x + .32f, 1.0f, .5f}, .24f, .24f, 16);
        lump(p, {x - 1.3f, 0, .15f}, {x + 1.5f, 1.35f, .85f}, SF_METAL, false);
      } else if (kind == 1) {  // a traction motor on trestles
        for (float e : {-.7f, .7f}) {
          p.st = S(0xa0822a, M_METAL, .6f);
          p.bbox({x + e - .06f, 0, .2f}, {x + e + .06f, .55f, .9f}, 4);
        }
        p.st = S(0x3c4044, M_METAL, .6f);
        p.cyl({x - .8f, .95f, .55f}, {x + .8f, .95f, .55f}, .4f, .4f, 18);
        p.st = S(0xb06a30, M_METAL, .35f, 0, .7f);
        p.cyl({x + .8f, .95f, .55f}, {x + 1.0f, .95f, .55f}, .2f, .2f, 14);
        p.st = S(0xa8adb0, M_METAL, .3f, 0, .6f);
        p.cyl({x - 1.05f, .95f, .55f}, {x - .8f, .95f, .55f}, .07f, .07f, 8);
        lump(p, {x - .9f, 0, .15f}, {x + 1.0f, 1.35f, .95f});
      } else {  // a pillar drill and a rack of shoes for the third rail
        p.st = S(0x5a6a70, M_METAL, .5f);
        p.bbox({x - .3f, 0, .15f}, {x + .3f, .1f, .8f}, 4);
        p.cyl({x, .1f, .32f}, {x, 1.9f, .32f}, .06f, .06f, 10, false);
        p.bbox({x - .25f, .95f, .3f}, {x + .25f, 1.0f, .75f});
        p.bbox({x - .17f, 1.5f, .2f}, {x + .17f, 1.95f, .8f});
        p.st = S(0xa8adb0, M_METAL, .3f, 0, .6f);
        p.cyl({x, 1.15f, .6f}, {x, 1.5f, .6f}, .015f, .035f, 8);
        lump(p, {x - .3f, 0, .15f}, {x + .3f, 1.95f, .8f});
        p.st = S(0x4f5a60, M_METAL, .6f);
        for (float v : {.3f, .9f, 1.5f}) p.bbox({x + .8f, v, .05f}, {x + 2.2f, v + .04f, .5f});
        for (float u : {.8f, 2.15f})
          for (float z : {.05f, .45f}) p.bbox({x + u, 0, z}, {x + u + .05f, 1.9f, z + .05f}, 4);
        for (int i = 0; i < 15; i++) {
          p.st = S(i % 3 ? 0x6a4a30u : 0x8a8f92u, M_METAL, .7f);
          const float a0 = x + .9f + (i % 5) * .25f, v = .345f + (i / 5) * .6f;
          p.bbox({a0, v, .1f}, {a0 + .18f, v + .14f, .44f}, 4);
        }
        lump(p, {x + .8f, 0, .05f}, {x + 2.2f, 1.9f, .5f});
      }
    }
  }
  // Where somebody lives behind the closed station.
  void camp(const Space &q) {
    const float mid = (q.s0 + q.s1) / 2, y = q.ya;
    if (!fine || !mine(mid)) return;
    MB p = spot(mid, q.o0, y);  // z from the back wall towards the door
    Rng r(1948);
    Kit::decal(p, {-2.2f, 1.0f, .012f}, {4.4f, 0, 0}, {0, 1.65f, 0}, Kit::tMtSleep, .03f);
    Kit::decal(p, {3.2f, .9f, .012f}, {2.0f, 0, 0}, {0, .8f, 0}, Kit::tTags[3]);
    Kit::decal(p, {-7.4f, 1.15f, .012f}, {2.2f, 0, 0}, {0, 1.1f, 0}, Kit::tMtOld[3]);
    for (int i = 0; i < 3; i++) {  // beds on pallets, each with a blanket of its own
      const float x = -8.2f + i * 2.5f, z = 3.35f;
      if (i == 2) continue;
      p.st = S(0x6b5236, M_WOOD, .95f);
      for (int j = 0; j < 5; j++) p.bbox({x - .48f + j * .21f, .08f, z - 1}, {x - .36f + j * .21f, .12f, z + 1});
      for (float w : {-.9f, 0.f, .8f}) p.bbox({x - .48f, 0, z + w}, {x + .48f, .08f, z + w + .1f}, 4);
      p.st = S(0xa89c84, M_CLOTH, .95f);
      p.bbox({x - .45f, .12f, z - .95f}, {x + .45f, .30f, z + .95f});
      p.st = S(i ? 0x3c5a44 : 0x7a2c2c, M_CLOTH, .95f);
      Kit::patch(p, 10, 10, [&](float u, float v) { return vec3{x + lerp(-.5f, .5f, u), .335f + .035f * sinf(u * 11 + i) * sinf(v * 9) - .16f * (fabsf(u - .5f) > .46f), z + lerp(.95f, -.45f, v)}; });
      p.st = S(0xd0c6ac, M_CLOTH, .95f);
      p.ball({x, .36f, z - .68f}, {.32f, .09f, .19f}, 12, 7);
      lump(p, {x - .48f, 0, z - 1}, {x + .48f, .32f, z + 1}, SF_WOOD);
    }
    // a fire in an oil drum, with a ring of seats
    p.st = S(0x5a3424, M_METAL, .85f);
    p.cyl({0, 0, 2.9f}, {0, .88f, 2.9f}, .29f, .29f, 18, false);
    for (float v : {.28f, .58f, .86f}) p.cyl({0, v, 2.9f}, {0, v + .025f, 2.9f}, .305f, .305f, 18);
    p.st = S(vec3{1.f, .42f, .10f}, M_GLOW, .4f, .7f);
    p.cyl({0, .74f, 2.9f}, {0, .78f, 2.9f}, .27f, .27f, 16);
    for (int i = 0; i < 7; i++) {
      const float t = i * 2.4f, w = .05f + .025f * i;
      p.st = S(i & 1 ? vec3{1.f, .62f, .16f} : vec3{1.f, .34f, .07f}, M_GLOW, .4f, .9f);
      p.cyl({cosf(t) * w, .78f, 2.9f + sinf(t) * w}, {cosf(t) * w * .5f, 1.0f + .05f * (i % 3), 2.9f + sinf(t) * w * .5f}, .05f, .004f, 6, false);
    }
    lump(p, {-.3f, 0, 2.6f}, {.3f, .9f, 3.2f});
    light(mid, q.o0 + 2.9f, y + 1.35f, vec3{2.0f, .95f, .34f}, 9);
    k.prop(PR_CRATES, xform(p.X, {1.5f, 0, 2.1f}), yaw(mid) + .5f);
    k.prop(PR_CHAIR, xform(p.X, {-1.15f, 0, 2.2f}), yaw(mid) + .6f);
    k.prop(PR_CHAIR, xform(p.X, {1.1f, 0, 3.7f}), yaw(mid) + 3.6f);
    k.prop(PR_CART, xform(p.X, {8.6f, 0, 1.3f}), yaw(mid) + .3f);
    // a shelf of books made of boards and bricks, a radio on top
    for (int i = 0; i < 3; i++) {
      p.st = S(0x6b4f34, M_WOOD, .9f);
      p.bbox({5.6f, .22f + i * .4f, .06f}, {7.6f, .26f + i * .4f, .34f});
      p.st = S(0x8a4632, M_BRICK, .95f);
      for (float x : {5.65f, 7.35f}) p.bbox({x, i * .4f + (i ? -.14f : 0.f), .1f}, {x + .2f, .22f + i * .4f, .3f}, 4 | 8);
      if (i == 2) break;
      for (float x = 5.92f; x < 7.25f;) {
        const float w = r.r(.025f, .06f), h = r.r(.18f, .27f);
        p.st = S(vec3{r.r(.2f, .6f), r.r(.15f, .45f), r.r(.12f, .4f)}, M_PLAIN, .8f);
        p.bbox({x, .26f + i * .4f, .1f}, {x + w, .26f + i * .4f + h, .3f}, 4);
        x += w + .004f;
      }
    }
    p.st = S(0x5a3a22, M_WOOD, .4f);
    p.bbox({6.3f, 1.06f, .1f}, {6.85f, 1.4f, .32f}, 4);
    p.st = S(0xffc060, M_GLOW, .4f, .5f);
    p.bbox({6.58f, 1.26f, .32f}, {6.8f, 1.33f, .326f}, 16);
    lump(p, {5.6f, 0, .05f}, {7.6f, 1.06f, .35f}, SF_WOOD);
    // bulbs on a wire somebody has tapped
    vec3 was;
    for (int i = 0; i <= 24; i++) {
      const float u = i / 24.f, sag = .22f * (1 - fabsf(sinf(u * PI * 3)));
      const vec3 c{lerp(-9.6f, 9.6f, u), q.h - .25f - .2f + sag, 1.4f + .5f * sinf(u * 5)};
      p.st = S(0x1a1a1a, M_RUBBER, .9f);
      if (i) p.cyl(was, c, .008f, .008f, 4, false);
      was = c;
      if (i % 4 != 2) continue;
      p.st = S(vec3{1.f, .78f, .42f}, M_GLOW, .4f, .8f);
      p.ball(c - vec3{0, .07f, 0}, {.035f, .05f, .035f}, 8, 6);
    }
    for (float x : {-6.4f, 6.4f}) light(mid + x, q.o0 + 1.9f, y + 2.5f, vec3{1.1f, .8f, .45f}, 7);
  }
  // ---- the yard: see YARD_* and parked() in metro_map.inl
  void shade(float s, float o, float y, float ceil, vec3 col, float r) {  // an enamel shade on a rod
    if (!mine(s)) return;
    MB q = spot(s, o, y);
    q.st = S(0x2c3a34, M_METAL, .5f);
    q.cyl({0, .2f, 0}, {0, ceil - y, 0}, .014f, .014f, 6, false);
    Kit::lathe(q, {0, 0, 0}, {0, 1, 0}, {{.27f, 0}, {.25f, .05f}, {.1f, .15f}, {.05f, .24f}, {0, .24f}}, 16);
    q.st = S(0xe6e2d4, M_PLAIN, .5f);
    Kit::lathe(q, {0, .145f, 0}, {0, -1, 0}, {{0, .01f}, {.09f, .01f}, {.25f, .14f}}, 16);
    q.st = S(col * .7f, M_GLOW, .4f, .85f);
    q.ball({0, .03f, 0}, {.06f, .08f, .06f}, 10, 7);
    light(s, o, y - .12f, col, r);
  }
  void wheelset(MB &p, float x, float z) {  // its axle across the walk
    p.st = S(0x6e5444, M_METAL, .7f);
    for (float e : {-.42f, .42f}) p.cyl({x, .42f, z + e - .08f}, {x, .42f, z + e + .08f}, .42f, .40f, 14);
    p.st = S(0x4a4440, M_METAL, .6f);
    p.cyl({x, .42f, z - .6f}, {x, .42f, z + .6f}, .08f, .08f, 10);
  }
  // A yellow engine, a flat car with rails and a van for the gang. x along the train from its middle, y above the rails.
  void workTrain(float s0, float o, float y) {
    auto frame = [&](MB &p, float hl) {
      p.st = S(0x2a2c2e, M_METAL, .7f);
      p.bbox({-hl, .78f, -1.35f}, {hl, 1.08f, 1.35f});
      for (float e : {-1.f, 1.f}) {
        p.bbox({e > 0 ? hl : -hl - .28f, .72f, -.14f}, {e > 0 ? hl + .28f : -hl, .98f, .14f}, e > 0 ? 1 : 2);
        const float b = e * (hl - 2.1f);
        p.st = S(0x3c3834, M_METAL, .8f);
        for (float z : {-1.06f, .94f}) p.bbox({b - 1.25f, .34f, z}, {b + 1.25f, .6f, z + .12f});
        p.bbox({b - .4f, .36f, -.94f}, {b + .4f, .78f, .94f}, 8);
        for (float w : {-.85f, .85f})
          for (float z : {-.76f, .76f}) {
            p.st = S(0x77797c, M_METAL, .5f, 0, .2f);
            p.cyl({b + w, .40f, z - .05f}, {b + w, .40f, z + .05f}, .40f, .40f, 16);
          }
        p.st = S(0x2a2c2e, M_METAL, .7f);
      }
    };
    auto hull = [&](float s, float hl, float top) { block(s - hl, s + hl, o - 1.4f, o + 1.4f, y + .3f, y + top, SF_METAL); };
    if (const float s = s0 + 6.6f; mine(s)) {
      MB p = spot(s, o, y);
      frame(p, 6.3f);
      hull(s, 6.3f, 3.5f);
      p.st = S(0xd8a61c, M_METAL, .5f);
      p.bbox({-5.7f, 1.08f, -.85f}, {1.4f, 2.55f, .85f}, 4 | 2);  // hood
      p.bbox({1.4f, 1.08f, -1.33f}, {4.5f, 2.2f, 1.33f}, 4);      // cab, its windows and its roof
      for (float x : {1.4f, 2.85f, 4.38f})
        for (float z : {-1.33f, 1.21f}) p.bbox({x, 2.2f, z}, {x + .12f, 3.15f, z + .12f}, 12);
      p.bbox({1.25f, 3.15f, -1.42f}, {4.65f, 3.3f, 1.42f});
      p.st = S(0x0e1418, M_PLAIN, .15f);
      p.bbox({1.46f, 2.2f, -1.27f}, {4.44f, 3.15f, 1.27f}, 12);
      p.st = S(0x1c1c1e, M_METAL, .6f);
      for (int i = 0; i < 9; i++)
        for (float e : {-1.f, 1.f}) p.bbox({-5.2f + i * .5f, 1.5f, e > 0 ? .85f : -.87f}, {-4.9f + i * .5f, 2.2f, e > 0 ? .87f : -.85f}, e > 0 ? 16 : 32);
      p.cyl({-3.6f, 2.55f, 0}, {-3.6f, 2.95f, 0}, .11f, .11f, 10);
      p.bbox({-1.6f, 2.55f, -.3f}, {-.2f, 2.68f, .3f}, 4);
      for (int i = 0; i < 9; i++) {  // stripes on both ends of the frame
        p.st = S(i & 1 ? 0xd8a61c : 0x1c1c1e, M_PAINT, .6f);
        for (float e : {-1.f, 1.f}) p.bbox({e > 0 ? 6.3f : -6.312f, .80f, -1.33f + i * .295f}, {e > 0 ? 6.312f : -6.3f, 1.06f, -1.33f + (i + 1) * .295f}, e > 0 ? 1 : 2);
      }
      p.st = S(0xb8bcbe, M_METAL, .4f, 0, .4f);
      for (float z : {-1.25f, 1.25f}) {
        p.cyl({-6.1f, 1.95f, z}, {1.3f, 1.95f, z}, .018f, .018f, 6, false);
        for (float x : {-6.1f, -4.2f, -2.3f, -.4f}) p.cyl({x, 1.08f, z}, {x, 1.95f, z}, .018f, .018f, 6, false);
      }
      for (float z : {-.5f, .5f}) {
        p.st = S(0x2a2c2e, M_METAL, .5f);
        p.cyl({-5.78f, 2.2f, z}, {-5.7f, 2.2f, z}, .15f, .15f, 12);
        p.st = S(0xc8c4b0, M_PLAIN, .2f);
        p.cyl({-5.79f, 2.2f, z}, {-5.78f, 2.2f, z}, .12f, .12f, 12);
      }
      for (float e : {-1.f, 1.f}) {
        MB t = spot(s, o, y, e < 0);
        Kit::decal(t, {e > 0 ? 1.55f : -4.35f, 1.35f, 1.336f}, {2.8f, 0, 0}, {0, .58f, 0}, Kit::tMtGang);
      }
    }
    if (const float s = s0 + 21; mine(s)) {  // the flat car
      MB p = spot(s, o, y);
      frame(p, 7.f);
      hull(s, 7.f, 1.7f);
      p.st = S(0x6b5236, M_WOOD, .95f);
      p.bbox({-6.95f, 1.08f, -1.33f}, {6.95f, 1.14f, 1.33f}, 4);
      for (float x : {-5.f, -1.7f, 1.7f, 5.f}) p.bbox({x - .1f, 1.14f, -1.1f}, {x + .1f, 1.24f, 1.1f}, 4);
      for (int i = 0; i < 7; i++) {  // rails
        p.st = S(i % 3 ? 0x6e5444u : 0x8a8f92u, M_METAL, .6f);
        const float z = -.95f + i * .16f;
        p.bbox({-6.2f, 1.24f, z - .06f}, {6.2f, 1.255f, z + .06f});
        p.bbox({-6.2f, 1.255f, z - .01f}, {6.2f, 1.36f, z + .01f}, 12);
        p.bbox({-6.2f, 1.36f, z - .034f}, {6.2f, 1.40f, z + .034f});
      }
      for (int i = 0; i < 12; i++) {  // and sleepers
        p.st = S(0x2f2923, M_WOOD, .95f);
        const float z = .34f + (i % 3) * .27f, v = 1.24f + (i % 2) * .165f, x = i < 6 ? -4.2f : 1.2f;
        p.bbox({x, v, z}, {x + 2.6f, v + .155f, z + .24f});
      }
    }
    if (const float s = s0 + 36.2f; mine(s)) {  // the van of the gang
      MB p = spot(s, o, y);
      frame(p, 6.6f);
      hull(s, 6.6f, 3.4f);
      p.st = S(0x6a3a2a, M_WOOD, .8f);
      p.bbox({-6.5f, 1.08f, -1.33f}, {6.5f, 3.15f, 1.33f}, 4);
      p.st = S(0x2f3234, M_METAL, .7f);
      p.bbox({-6.6f, 3.15f, -1.42f}, {6.6f, 3.28f, 1.42f});
      p.cyl({-4.6f, 3.28f, .6f}, {-4.6f, 3.75f, .6f}, .08f, .08f, 10);
      for (float e : {-1.f, 1.f}) {
        MB t = spot(s, o, y, e < 0);
        t.st = S(0x54301f, M_WOOD, .85f);
        t.bbox({-1.1f, 1.12f, 1.33f}, {1.1f, 2.95f, 1.38f}, 16);
        t.st = S(0x2f3234, M_METAL, .6f);
        t.bbox({-1.3f, 2.95f, 1.33f}, {2.4f, 3.03f, 1.41f}, 16);
        t.bbox({.85f, 1.8f, 1.38f}, {.92f, 2.1f, 1.42f}, 16);
        t.st = S(0x0e1418, M_PLAIN, .15f);
        for (float x : {-4.9f, 3.6f}) t.bbox({x, 1.95f, 1.33f}, {x + 1.1f, 2.6f, 1.345f}, 16);
        Kit::decal(t, {-3.4f, 1.7f, 1.338f}, {1.9f, 0, 0}, {0, .4f, 0}, Kit::tMtGang);
      }
    }
  }
  void yard(const Space &q) {
    const float s0 = std::max(q.s0, a), s1 = std::min(q.s1, b), y = q.ya, g = y - BALLAST, top = y + q.h;
    if (s1 <= s0) return;
    const float *T = metro::YARD_TRACK, END = 3.2f;
    for (int i = 0; i < 4; i++) {
      const float in = i < 2 ? 1.f : -1.f, e = i == 0 || i == 3 ? metro::YARD_FAN_0 : q.s1;
      std::vector<Rect> pit;
      if (i == 0) pit.push_back({metro::PIT_0 - .3f, 0, metro::PIT_1 + .3f, 1});
      for (const Rect &r : carve({std::max(s0, END), 0, std::min(s1, e), 1}, pit))
        if (r.u1 > r.u0) track(r.u0, r.u1, T[i], y, in);
    }
    m.st = S(0xa4a6a6, M_METAL, .35f, 0, .45f);
    for (int i : {0, 3}) bent([&](float s) { return metro::yardO(i, s); }, metro::YARD_FAN_0, metro::YARD_FAN_1, 30, s0, s1, y);
    m.st = S(0xa4a6a6, M_METAL, .35f, 0, .45f);  // over the pit the rails lie on its edges
    const float p0 = std::max(s0, metro::PIT_0 - .3f), p1 = std::min(s1, metro::PIT_1 + .3f);
    for (float e : {-.7525f, .7525f})
      if (p1 > p0) bar(p0, p1, T[0] + e - .036f, T[0] + e + .036f, g, y, BELOW | BACK | AHEAD);
    if (!fine) return;
    m.st = S(0x2f2923, M_WOOD, .95f);
    for (float s = from(std::max(s0, metro::YARD_FAN_0), .66f); s < std::min(s1, metro::YARD_FAN_1); s += .66f)
      for (int i : {0, 3}) {
        const float e = i ? 1.f : -1.f, c = fabsf(metro::yardO(i, s)), lo = std::max(c - 1.3f, 3.42f), hi = c + 1.3f;
        if (hi - lo > .15f) bar(s - .11f, s + .11f, e > 0 ? lo : -hi, e > 0 ? hi : -lo, y - BALLAST - .02f, y - .17f, BELOW);
      }
    if (p1 > p0) {  // the pit: steps at both ends, lamps in its walls
      const float u0 = std::max(s0, metro::PIT_0), u1 = std::min(s1, metro::PIT_1), f = y + metro::PIT_Y, lo = T[0] - metro::PIT_HW, hi = T[0] + metro::PIT_HW;
      const int n = std::max(1, (int)roundf((g - f) / metro::STEP));
      const float run = n * metro::TREAD;
      m.st = S(0xb8b4a4, M_TILE, .85f, 0, TL_SQUARE / 8.f);
      for (float e : {-1.f, 1.f}) {
        side(e < 0 ? lo : hi, -e, u0, u1, f, g);
        block(u0, u1, e < 0 ? lo - .3f : hi, e < 0 ? lo : hi + .3f, f, g - .3f);
      }
      if (metro::PIT_0 >= s0 && metro::PIT_0 < s1) across(metro::PIT_0, 1, lo, hi, f, g);
      if (metro::PIT_1 > s0 && metro::PIT_1 <= s1) across(metro::PIT_1, -1, lo, hi, f, g);
      m.st = S(0x6f6b62, M_TILE, .9f, 0, TL_QUARRY / 8.f);
      level(1, u0, u1, lo, hi, f, f);
      block(u0, u1, lo, hi, f - .3f, f);
      if (mine(metro::PIT_0 + run / 2)) steps(metro::PIT_0 + run, metro::PIT_0, lo, hi, f, g, f, plain(0x77736a), plain(0x77736a), 0xd8a61c, false);
      if (mine(metro::PIT_1 - run / 2)) steps(metro::PIT_1 - run, metro::PIT_1, lo, hi, f, g, f, plain(0x77736a), plain(0x77736a), 0xd8a61c, false);
      for (float s = metro::PIT_0 + 4; s < metro::PIT_1 - 3; s += 5.5f) {
        if (!mine(s)) continue;
        for (float e : {-1.f, 1.f}) {
          const float i = e < 0 ? lo : hi;
          m.st = S(vec3{1.f, .92f, .72f}, M_GLOW, .4f, .6f);
          bar(s - .5f, s + .5f, std::min(i, i - e * .05f), std::max(i, i - e * .05f), f + .62f, f + .74f, e < 0 ? LEFT : RIGHT);
        }
        light(s, T[0], f + .7f, vec3{1.2f, 1.05f, .75f}, 4.5f);
      }
    }
    // Steel: one row in the middle, one on either side of it while there is room between the tracks.
    for (float s = from(s0, BAY); s < s1; s += BAY) {
      m.st = S(0x4a5650, M_METAL, .65f);
      if (s > .5f && s < q.s1 - .5f) bar(s - .15f, s + .15f, q.o0, q.o1, top - .5f, top, ABOVE | LEFT | RIGHT);
      if (s < 3 || s > q.s1 - 2) continue;
      for (float o : {-4.1f, 0.f, 4.1f}) {
        if (o != 0 && (s > metro::YARD_FAN_0 - 6 || (int)roundf(s / BAY) % 2)) continue;
        m.st = S(0x4a5650, M_METAL, .65f);
        bar(s - .13f, s + .13f, o - .15f, o - .125f, g, top - .5f, BELOW | ABOVE);
        bar(s - .13f, s + .13f, o + .125f, o + .15f, g, top - .5f, BELOW | ABOVE);
        bar(s - .014f, s + .014f, o - .125f, o + .125f, g, top - .5f, BELOW | ABOVE | LEFT | RIGHT);
        block(s - .13f, s + .13f, o - .15f, o + .15f, g, top, SF_METAL, true);
        if (o == 0 && (int)roundf(s / BAY) % 4 == 0)
          for (float e : {-1.f, 1.f}) {
            MB n = spot(s, e * .15f, y + 1.7f, e < 0);
            Kit::decal(n, {-.13f, 0, .012f}, {.26f, 0, 0}, {0, .26f, 0}, Kit::tMtTrackNo[e < 0 ? 1 : 2]);
          }
      }
    }
    if (mine(END))
      for (int i = 0; i < 4; i++) {  // where the tracks end
        MB p = spot(END, T[i], y);
        p.st = S(0x3c3834, M_METAL, .7f);
        for (float z : {-.75f, .75f}) {
          p.bbox({-.35f, -BALLAST, z - .09f}, {-.1f, 1.05f, z + .09f}, 4);
          p.quadFacing({-.35f, .8f, z - .05f}, {-.35f, .8f, z + .05f}, {-1.3f, -.2f, z + .05f}, {-1.3f, -.2f, z - .05f}, {-1, 1, 0});
        }
        for (int j = 0; j < 8; j++) {
          p.st = S(j & 1 ? 0xc8c4b8 : 0xb3201c, M_PAINT, .6f);
          p.bbox({-.38f, .72f, -1.2f + j * .3f}, {.02f, 1.02f, -.9f + j * .3f}, j == 0 ? 16 : j == 7 ? 32 : 48);
        }
        lump(p, {-.4f, -BALLAST, -1.2f}, {.05f, 1.05f, 1.2f}, SF_METAL, false);
        p.st = S(0xff2a1a, M_GLOW, .4f, .8f);
        p.ball({.03f, 1.16f, 0}, {.06f, .07f, .07f}, 8, 6);
      }
    // The walk along the left wall, its lamps, and what stands there.
    m.st = S(0xa88a2c, M_PAINT, .85f);
    for (float s = from(s0, 2); s < std::min(s1, metro::YARD_FAN_1); s += 2)
      if (s > 2) bar(s, s + 1.2f, -7.98f, -7.9f, g, g + .006f, BELOW);
    for (float s = from(s0, 9) + 4.5f; s < s1; s += 9) shade(s, -8.5f, y + 3.1f, top, vec3{1.5f, 1.16f, .68f}, 9.5f);
    for (float s = from(s0, 13.5f) + 6.75f; s < s1; s += 13.5f) shade(s, 2.1f, y + 4.1f, top, vec3{1.5f, 1.45f, 1.2f}, 13);
    const auto doors = doorsAt(q.o0);
    for (const Rect &d : doors)
      if (const float s = (d.u0 + d.u1) / 2; mine(s)) doorFrame(s, q.o0, 1, y, 0x4a5650, Kit::tMtStaff);
    Rng r((uint32_t)(s0 * 3 + 11));
    for (float s = from(s0, 6) + 3; s < s1; s += 6) {
      if (!mine(s) || hits(doors, s, 2.6f)) continue;
      MB p = spot(s, q.o0, g);
      switch ((int)(s / 6) % 7) {
        case 0:
        case 1:
          for (float x : {-1.1f, 0.f, 1.1f}) wheelset(p, x, .72f);
          lump(p, {-1.5f, 0, .1f}, {1.5f, .84f, 1.33f});
          break;
        case 2:  // sand for the brakes
          p.st = S(0x4a5650, M_METAL, .6f);
          p.bbox({-.9f, 0, .05f}, {.9f, .9f, .8f}, 4 | 16);
          p.st = S(0xd8a61c, M_METAL, .6f);
          p.bbox({-.95f, .9f, .02f}, {.95f, .96f, .86f}, 0);
          lump(p, {-.95f, 0, .02f}, {.95f, .96f, .86f});
          break;
        case 3:
          for (int i = 0; i < 5; i++) {
            p.st = S(0x2f2923, M_WOOD, .95f);
            p.bbox({-1.3f, (i / 3) * .17f, .1f + (i % 3) * .31f + (i / 3) * .15f}, {1.3f, .155f + (i / 3) * .17f, .35f + (i % 3) * .31f + (i / 3) * .15f}, 4);
          }
          lump(p, {-1.3f, 0, .1f}, {1.3f, .33f, .96f}, SF_WOOD);
          break;
        case 4:
          for (int i = 0; i < 3; i++) {
            p.st = S(i == 1 ? 0x8a3a20 : 0x2c5a8c, M_METAL, .6f);
            const vec3 c{-.75f + i * .7f, 0, .42f + .1f * (i & 1)};
            p.cyl(c, c + vec3{0, .88f, 0}, .29f, .29f, 16);
            for (float v : {.29f, .58f}) p.cyl(c + vec3{0, v, 0}, c + vec3{0, v + .02f, 0}, .303f, .303f, 16, false);
          }
          lump(p, {-1.05f, 0, .12f}, {.95f, .88f, .82f});
          break;
        case 5: k.prop(PR_CRATES, xform(p.X, {0, 0, .6f}), yaw(s)); break;
        default:
          Kit::decal(p, {-.5f, 1.5f, .012f}, {1, 0, 0}, {0, .8f, 0}, Kit::tMtSlow);
          break;
      }
    }
    for (float s : {26.f, 88.f})
      if (mine(s)) picture(q.o0, 1, s, y + 2.5f, 4.2f, .735f, Kit::tMtYard, .03f);
    m.st = S(0x7a2c22, M_METAL, .6f);  // the main for the sprinklers, and cables
    const auto c = cuts(s0, s1);
    for (size_t i = 1; i < c.size(); i++) m.cyl(at(c[i - 1], q.o1 - .2f, y + 3.5f), at(c[i], q.o1 - .2f, y + 3.5f), .08f, .08f, 8, false);
    for (int i = 0; i < 3; i++) {
      m.st = S(0x1d1e20, M_RUBBER, .8f);
      bar(s0, s1, q.o1 - .165f, q.o1 - .1f, y + 2.6f + i * .16f, y + 2.665f + i * .16f, BACK | AHEAD);
    }
    for (const metro::Parked &c0 : metro::parked()) {
      const float lo = std::max(s0, c0.s - TRAIN_HL), hi = std::min(s1, c0.s + TRAIN_HL);
      if (hi > lo) block(lo, hi, T[c0.track] - metro::CAR_HW, T[c0.track] + metro::CAR_HW, y + .36f, y + 3.62f, SF_METAL);
    }
    workTrain(metro::WORK_0, T[3], y);
  }
  static constexpr float TRAIN_HL = 9.f;
  void build() {
    for (const Space *q : all) {
      shell(*q);
      switch (q->kind) {
        case metro::SP_TUNNEL: tunnel(*q); break;
        case metro::SP_PLATFORM: platform(*q); break;
        case metro::SP_MEZZ: hall(*q); break;
        case metro::SP_PASSAGE: passage(*q); break;
        case metro::SP_STAIR: stair(*q); break;
        case metro::SP_ESCALATOR: escalator(*q); break;
        case metro::SP_ENTRANCE: entrance(*q); break;
        case metro::SP_GALLERY: gallery(*q); break;
        case metro::SP_HATCH: hatch(*q); break;
        case metro::SP_FAN:
        case metro::SP_PUMP:
        case metro::SP_POWER:
        case metro::SP_SIGNAL:
        case metro::SP_STAFF:
        case metro::SP_STORE: plant(*q); break;
        case metro::SP_CAMP: camp(*q); break;
        case metro::SP_YARD: yard(*q); break;
        default: break;
      }
    }
  }
};
void Kit::metroNear(int line, float s0, float s1) {
  MetroDig d(*this, line, s0, s1, true);
  d.wreckable = true;
  d.build();
}
void Kit::metroFar(int line, float s0, float s1) { MetroDig(*this, line, s0, s1, false).build(); }

// Railing, lamps and the name over the top step. It belongs to the street, which one sees from farther away than the metro.
void Kit::metroHead(int way) {
  const metro::WayDef &w = metro::wayDefs()[way];
  MetroDig d(*this, w.line, 1e9f, -1e9f, true);
  if (w.kind == metro::WAY_HATCH) {
    const float e = w.s + w.down * metro::HATCH_L, s0 = std::min(w.s, e), s1 = std::max(w.s, e), o0 = w.o - metro::HATCH_HW, o1 = w.o + metro::HATCH_HW;
    d.m.st = S(0x5c605e, M_METAL, .55f, 0, .5f);
    d.bar(s0, (s0 + s1) / 2 - .01f, o0, o1, CURB, CURB + .012f, MetroDig::BELOW);
    d.bar((s0 + s1) / 2 + .01f, s1, o0, o1, CURB, CURB + .012f, MetroDig::BELOW);
    return;
  }
  const MetroStyle &y = metroStyle(metro::stopDefs()[MetroDig::stopOf(w)].look);
  const MetroArt &art = tMtStop[MetroDig::stopOf(w)];
  const float hw = metro::WAY_HW + .09f, s0 = w.s, s1 = w.s + w.down * (metro::WAY_OPEN + .09f);
  const bool house = w.kind == metro::WAY_HOUSE;
  if (house) d.headhouse(w, y, art);
  for (float e : {-1.f, 1.f}) {  // a kerb of stone that keeps the rain out, the railing on it
    const float o = w.o + e * hw;
    d.m.st = S(0x9a9488, M_STONE, .8f, 0, .8f);
    d.bar(std::min(s0, s1), std::max(s0, s1), o - .08f, o + .08f, CURB, CURB + .16f, MetroDig::BELOW);
    d.railing(s0 + w.down * .06f, o, CURB + .16f, s1, o, CURB + .16f, y, .95f);
  }
  d.m.st = S(0x9a9488, M_STONE, .8f, 0, .8f);
  d.bar(std::min(s1 - .08f, s1 + .08f), std::max(s1 - .08f, s1 + .08f), w.o - hw + .08f, w.o + hw - .08f, CURB, CURB + .16f, MetroDig::BELOW | MetroDig::LEFT | MetroDig::RIGHT);
  d.railing(s1, w.o - hw, CURB + .16f, s1, w.o + hw, CURB + .16f, y, .95f);
  if (house) return;
  for (float e : {-1.f, 1.f}) {  // green globes: this way is always open
    MB m = d.spot(w.s + w.down * .06f, w.o + e * hw, CURB);
    m.st = S(y.steel, M_METAL, .42f);
    lathe(m, {0, 0, 0}, {0, 1, 0}, {{.13f, 0}, {.13f, .20f}, {.13f, .20f}, {.07f, .29f}, {.055f, .33f}, {.045f, 2.55f}, {.045f, 2.55f}, {.1f, 2.62f}, {.12f, 2.66f}, {.12f, 2.66f}, {0, 2.66f}}, 10);
    m.st = S(0x5cff9a, M_GLOW, .4f, .10f);
    m.ball({0, 2.82f, 0}, {.17f, .17f, .17f}, 14, 9);
    m.st = S(0xf2f0e4, M_GLOW, .4f, .05f);
    m.cyl({0, 2.64f, 0}, {0, 2.68f, 0}, .13f, .13f, 12);
    solid(SOL_CYL, d.at(w.s + w.down * .06f, w.o + e * hw, 0), {.08f, 0, .08f}, 0, CURB, CURB + 2.9f, CURB + 2.9f, SF_METAL, true);
  }
  MB m = d.spot(w.s + w.down * .06f, w.o, CURB + 2.16f, false, w.down > 0 ? PI / 2 : -PI / 2);
  m.st = S(0x141414, M_METAL, .5f);
  m.bbox({-hw, 0, -.035f}, {hw, .4f, .035f});
  for (float e : {-1.f, 1.f}) {
    MB t = d.spot(w.s + w.down * .06f, w.o, CURB + 2.16f, false, e * w.down > 0 ? PI / 2 : -PI / 2);
    decal(t, {-hw + .05f, .01f, .042f}, {2 * hw - .1f, 0, 0}, {0, .38f, 0}, art.head, .12f);
  }
}
}  // namespace gridlock_kit_impl
