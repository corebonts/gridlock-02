#include "game.h"
// A metro car of the late eighties: ribbed stainless steel, bucket seats, maps over the doors. Everything is made from the measures in TrainPlan, which is also
// what one bumps into. Two kinds of insides; the line's letter, colour and stops come from metro::map().
using P = TrainPlan;

namespace {
struct Inside {
  unsigned wall, seatA, seatB, floor, ceil, trim;
};
const Inside INSIDE[2] = {{0xcfc3a4, 0xd9762a, 0xe3a63a, 0x5a4c40, 0xd9d4c4, 0x8a5a2c},   // orange and brown
                          {0xbfc4c6, 0x3f5f88, 0x7f93a8, 0x4a4c50, 0xdcdedc, 0x3a4450}};  // grey and blue
struct LineArt {
  vec4 front, side, strip;
};
std::vector<LineArt> sLine;  // by line; empty ones where no train runs
vec4 sAd[6], sDoor, sSeat, sWay, sCab;

struct Art {
  bool ready = false;
  GpuMesh body[2], leaf[2][2], head, tail;  // leaf: [side][which of the two], all of a car at once
  std::vector<GpuMesh> sign;                // by line
  GpuMesh stairs;                           // all steps of an escalator, from its foot along +x; they move on by less than one
} art;

void decal(MB &m, vec3 a, vec3 r, vec3 u, vec4 uv, float emis = 0) {
  m.st = S(0xffffff, M_SIGN, .55f, emis);
  m.quadUV(a, a + r, a + r + u, a + u, uv);
}
// A wall at z, drawn towards `to`, with openings left out. Openings are (x0, y0, x1, y1) and do not overlap in x.
void wall(MB &m, float z, float to, float x0, float x1, float y0, float y1, const std::vector<vec4> &open) {
  auto put = [&](float a, float b, float c, float d) {
    if (b - a > .002f && d - c > .002f) m.quadFacing({a, c, z}, {b, c, z}, {b, d, z}, {a, d, z}, {0, 0, to});
  };
  float at = x0;
  for (const vec4 &q : open) {
    put(at, q.x, y0, y1);
    put(q.x, q.z, y0, q.y);
    put(q.x, q.z, q.w, y1);
    at = q.z;
  }
  put(at, x1, y0, y1);
}
// The edges of an opening through a wall that reaches from z0 to z1. With a sill only if it does not reach the floor.
void edges(MB &m, const vec4 &q, float z0, float z1, bool sill) {
  m.quadFacing({q.x, q.y, z0}, {q.x, q.y, z1}, {q.x, q.w, z1}, {q.x, q.w, z0}, {1, 0, 0});
  m.quadFacing({q.z, q.y, z0}, {q.z, q.y, z1}, {q.z, q.w, z1}, {q.z, q.w, z0}, {-1, 0, 0});
  m.quadFacing({q.x, q.w, z0}, {q.z, q.w, z0}, {q.z, q.w, z1}, {q.x, q.w, z1}, {0, -1, 0});
  if (sill) m.quadFacing({q.x, q.y, z0}, {q.z, q.y, z0}, {q.z, q.y, z1}, {q.x, q.y, z1}, {0, 1, 0});
}
const Finish steel() { return S(0xb4b8bc, M_METAL, .38f, 0, .35f); }
const Finish dark() { return S(0x23252a, M_METAL, .7f); }
const Finish pane() { return S(0xa8b4b8, M_PANE, .05f, 0, .04f); }

constexpr float SKIRT = P::FLOOR - .24f, WIN0 = P::FLOOR + .92f, WIN1 = P::FLOOR + 1.72f;
std::vector<vec4> windows(int side) {  // side 0: z < 0
  std::vector<vec4> v;
  v.push_back({-P::HL + .25f, WIN0, P::DOOR_X[0] - P::DOOR_HW - P::SLIDE - .08f, WIN1});
  for (int i = 0; i + 1 < P::DOORS; i++) v.push_back({P::DOOR_X[i] + P::DOOR_HW + P::SLIDE + .08f, WIN0, P::DOOR_X[i + 1] - P::DOOR_HW - P::SLIDE - .08f, WIN1});
  const float x0 = P::DOOR_X[P::DOORS - 1] + P::DOOR_HW + P::SLIDE + .08f;
  v.push_back({side ? x0 + .1f : x0, WIN0, P::HL - .25f, WIN1});
  return v;
}
std::vector<vec4> holes(int side) {
  std::vector<vec4> v = windows(side);
  for (float x : P::DOOR_X) v.push_back({x - P::DOOR_HW, SKIRT, x + P::DOOR_HW, P::DOOR_TOP});
  std::sort(v.begin(), v.end(), [](const vec4 &a, const vec4 &b) { return a.x < b.x; });
  return v;
}
// The roof from the left gutter over the top to the right one, (z, y).
const vec2 ROOF[] = {{-P::HW, P::CEIL}, {-1.46f, 3.40f}, {-1.28f, 3.50f}, {-.9f, 3.575f}, {-.45f, 3.61f}, {0, P::ROOF}, {.45f, 3.61f}, {.9f, 3.575f}, {1.28f, 3.50f}, {1.46f, 3.40f}, {P::HW, P::CEIL}};

void shell(MB &m) {
  const float L = P::HL;
  for (int k = 0; k < 2; k++) {
    const float e = k ? 1.f : -1.f, z = e * P::HW;
    m.st = steel();
    wall(m, z, e, -L, L, SKIRT, P::CEIL, holes(k));
    for (const vec4 &q : windows(k)) {
      m.st = S(0x3a3d40, M_RUBBER, .7f);
      edges(m, q, std::min(z, e * P::IW), std::max(z, e * P::IW), true);
      m.st = pane();
      const float g = e * (P::HW - .03f);
      m.quadFacing({q.x, q.y, g}, {q.z, q.y, g}, {q.z, q.w, g}, {q.x, q.w, g}, {0, 0, e});
    }
    for (float x : P::DOOR_X) {
      m.st = S(0x8e9296, M_METAL, .45f);
      for (float w : {-1.f, 1.f}) {  // where the leaves come out of the wall
        const float a = x + w * P::DOOR_HW;
        m.quadFacing({a, P::FLOOR, e * P::IW}, {a, P::FLOOR, z}, {a, P::DOOR_TOP, z}, {a, P::DOOR_TOP, e * P::IW}, {-w, 0, 0});
      }
      m.quadFacing({x - P::DOOR_HW, P::DOOR_TOP, e * P::IW}, {x + P::DOOR_HW, P::DOOR_TOP, e * P::IW}, {x + P::DOOR_HW, P::DOOR_TOP, z}, {x - P::DOOR_HW, P::DOOR_TOP, z}, {0, -1, 0});
      m.st = S(0xb9a24a, M_METAL, .6f);  // the sill, and a step in front of it
      m.bbox({x - P::DOOR_HW, SKIRT, std::min(e * P::IW, z + e * .035f)}, {x + P::DOOR_HW, P::FLOOR + .004f, std::max(e * P::IW, z + e * .035f)}, k ? 16 : 32);
    }
    // Ribs under the windows, and one over them.
    std::vector<float> cut{-L};
    for (float x : P::DOOR_X) cut.push_back(x - P::DOOR_HW), cut.push_back(x + P::DOOR_HW);
    cut.push_back(L);
    m.st = S(0xc2c6ca, M_METAL, .3f, 0, .35f);
    for (size_t i = 0; i + 1 < cut.size(); i += 2)
      for (float y : {1.08f, 1.24f, 1.40f, 1.56f, 1.72f, 2.96f}) m.bbox({cut[i] + .01f, y, k ? z : z - .016f}, {cut[i + 1] - .01f, y + .055f, k ? z + .016f : z}, k ? 16 : 32);
  }
  m.st = S(0x9a9ea0, M_METAL, .55f, 0, .2f);
  const int n = sizeof ROOF / sizeof *ROOF;
  auto slope = [&](int i) {
    const vec2 a = ROOF[std::max(i - 1, 0)], b = ROOF[std::min(i + 1, n - 1)];
    return norm(vec3{0, b.x - a.x, -(b.y - a.y)});
  };
  for (int i = 0; i + 1 < n; i++) {
    const vec2 a = ROOF[i], b = ROOF[i + 1];
    const uint32_t v = m.vert({-L, a.y, a.x}, slope(i), {-L, a.x});
    m.vert({L, a.y, a.x}, slope(i), {L, a.x});
    m.vert({L, b.y, b.x}, slope(i + 1), {L, b.x});
    m.vert({-L, b.y, b.x}, slope(i + 1), {-L, b.x});
    m.tri(v, v + 2, v + 1);
    m.tri(v, v + 3, v + 2);
  }
  m.st = S(0x6c6f70, M_METAL, .7f);
  for (float x : {-4.6f, 4.6f}) m.bbox({x - 1.3f, 3.57f, -.62f}, {x + 1.3f, 3.70f, .62f}, 4);  // ventilators
  // The ends, with a door in the middle and a window on either side.
  for (float e : {-1.f, 1.f}) {
    const float x = e * L, in = e * (L - .08f);
    MB q = m;
    q.X = m.X * mAt({0, 0, 0}, e > 0 ? -PI / 2 : PI / 2);  // turned so that its z looks out of the end of the car
    (void)x;
    const std::vector<vec4> open = {{-1.26f, WIN0 + .05f, -.58f, WIN1 + .02f}, {-.27f, WIN0, .27f, WIN1 + .06f}, {.58f, WIN0 + .05f, 1.26f, WIN1 + .02f}};
    q.st = steel();
    wall(q, L, 1, -P::HW, P::HW, SKIRT, P::CEIL, open);
    for (int i = 0; i + 1 < n; i++) {  // the gable under the roof
      const uint32_t v = q.vert({0, P::CEIL, L}, {0, 0, 1}, {0, 0});
      q.vert({ROOF[i].x, ROOF[i].y, L}, {0, 0, 1}, {ROOF[i].x, .1f});
      q.vert({ROOF[i + 1].x, ROOF[i + 1].y, L}, {0, 0, 1}, {ROOF[i + 1].x, .1f});
      q.tri(v, v + 2, v + 1);
    }
    for (const vec4 &w : open) {
      q.st = S(0x3a3d40, M_RUBBER, .7f);
      edges(q, w, L - .08f, L, true);
      q.st = pane();
      q.quadFacing({w.x, w.y, L - .03f}, {w.z, w.y, L - .03f}, {w.z, w.w, L - .03f}, {w.x, w.w, L - .03f}, {0, 0, 1});
    }
    q.st = S(0x7c8084, M_METAL, .5f);  // the frame of the end door, its handle, and bars to hold on to
    for (float w : {-.42f, .38f}) q.bbox({w, P::FLOOR - .1f, L}, {w + .04f, P::FLOOR + 1.95f, L + .018f}, 16);
    q.bbox({-.42f, P::FLOOR + 1.95f, L}, {.42f, P::FLOOR + 1.99f, L + .018f}, 16);
    q.bbox({.24f, P::FLOOR + .78f, L}, {.34f, P::FLOOR + .82f, L + .05f}, 16);
    for (float w : {-.5f, .5f}) q.cyl({w, P::FLOOR + .2f, L + .06f}, {w, P::FLOOR + 1.3f, L + .06f}, .016f, .016f, 6);
    q.st = dark();
    q.bbox({-1.3f, SKIRT - .12f, L - .2f}, {1.3f, SKIRT + .08f, L + .13f});  // anticlimber and coupler
    q.bbox({-.16f, .42f, L - .5f}, {.16f, .72f, L + .19f});
    (void)in;
  }
}
void below(MB &m) {
  m.st = dark();
  m.quadFacing({-P::HL, SKIRT, -P::HW}, {P::HL, SKIRT, -P::HW}, {P::HL, SKIRT, P::HW}, {-P::HL, SKIRT, P::HW}, {0, -1, 0});
  m.bbox({-4.4f, .34f, -1.18f}, {-1.3f, SKIRT, 1.18f}, 8);
  m.bbox({-.9f, .42f, -1.24f}, {1.5f, SKIRT, -.2f}, 8);
  m.bbox({-.6f, .46f, .1f}, {1.1f, SKIRT, 1.24f}, 8);
  m.bbox({1.9f, .36f, -1.1f}, {4.4f, SKIRT, 1.1f}, 8);
  for (float b : {-P::BOGIE, P::BOGIE}) {
    for (float e : {-1.f, 1.f}) {
      m.st = S(0x33302c, M_METAL, .8f);
      m.bbox({b - 1.5f, .34f, e * 1.02f - .07f}, {b + 1.5f, .58f, e * 1.02f + .07f});
      m.bbox({b - .35f, .58f, e * 1.02f - .11f}, {b + .35f, SKIRT, e * 1.02f + .11f}, 8);
      m.st = S(0x6a4a30, M_METAL, .8f);
      m.bbox({b - .28f, .17f, std::min(e * 1.09f, e * 1.36f)}, {b + .28f, .24f, std::max(e * 1.09f, e * 1.36f)});  // the shoe over the third rail
      for (float w : {-1.05f, 1.05f}) {
        m.st = S(0x77797c, M_METAL, .4f, 0, .3f);
        m.cyl({b + w, .42f, e * .70f}, {b + w, .42f, e * .82f}, .42f, .41f, 18);
        m.st = S(0x3c3834, M_METAL, .8f);
        m.cyl({b + w, .42f, e * .82f}, {b + w, .42f, e * .95f}, .15f, .13f, 10);
      }
    }
    m.st = S(0x3c3834, M_METAL, .8f);
    for (float w : {-1.05f, 1.05f}) m.cyl({b + w, .42f, -.7f}, {b + w, .42f, .7f}, .08f, .08f, 8, false);
    m.bbox({b - .45f, .36f, -.95f}, {b + .45f, .70f, .95f});
  }
}
void room(MB &m, const Inside &y) {
  const float L = P::HL - .08f, W = P::IW, F = P::FLOOR, C = P::CEIL - .03f;
  m.st = S(y.floor, M_TILE, .75f, 0, TL_TERRAZZO / 8.f);
  m.quadFacing({-L, F, -W}, {L, F, -W}, {L, F, W}, {-L, F, W}, {0, 1, 0});
  m.st = S(y.ceil, M_PLAIN, .6f);
  m.quadFacing({-L, C, -W}, {L, C, -W}, {L, C, W}, {-L, C, W}, {0, -1, 0});
  for (int k = 0; k < 2; k++) {
    const float e = k ? 1.f : -1.f, z = e * W;
    m.st = S(y.wall, M_PLAIN, .55f);
    std::vector<vec4> open = holes(k);
    for (vec4 &q : open)
      if (q.y < F) q.y = F;
    wall(m, z, -e, -L, L, F, C, open);
    m.st = S(y.trim, M_PLAIN, .6f);  // a kick strip, and the sloping cove with the advertisements
    std::vector<float> cut{-L};
    for (float x : P::DOOR_X) cut.push_back(x - P::DOOR_HW), cut.push_back(x + P::DOOR_HW);
    cut.push_back(k ? P::CAB_X : L);
    for (size_t i = 0; i + 1 < cut.size(); i += 2) m.bbox({cut[i], F, std::min(z, z - e * .012f)}, {cut[i + 1], F + .12f, std::max(z, z - e * .012f)}, 4 | (k ? 32 : 16));
    const float y0 = WIN1 + .10f, y1 = y0 + .30f;
    for (size_t i = 0, a = 0; i + 1 < cut.size(); i += 2) {
      const float x0 = cut[i] + .06f, x1 = cut[i + 1] - .06f;
      const int n = std::max(1, (int)((x1 - x0) / .95f));
      for (int j = 0; j < n; j++, a++) {
        const float w = (x1 - x0) / n, u = x0 + w * j + .02f;
        // leaning out a little at the top
        const vec3 lo{k ? u + w - .04f : u, y0, z - e * .012f}, r{k ? -(w - .04f) : w - .04f, 0, 0}, up{0, y1 - y0, -e * .05f};
        decal(m, lo, r, up, sAd[(a * 5 + k * 3 + i) % 6], .10f);
      }
    }
    for (float x : P::DOOR_X) decal(m, {k ? x + .6f : x - .6f, P::DOOR_TOP + .012f, z - e * .008f}, {k ? -1.2f : 1.2f, 0, 0}, {0, C - P::DOOR_TOP - .03f, 0}, sDoor, .12f);
  }
  for (float z : {-.62f, .62f}) {  // two rows of tubes behind a diffuser
    m.st = S(vec3{.96f, 1.f, .93f}, M_GLOW, .5f, .62f);
    m.bbox({-L + .3f, C - .035f, z - .10f}, {P::CAB_X - .1f, C, z + .10f}, 8);
    m.st = S(y.trim, M_METAL, .5f);
    for (float d : {-.125f, .105f}) m.bbox({-L + .3f, C - .045f, z + d}, {P::CAB_X - .1f, C, z + d + .02f}, 8);
  }
  // Inside of the two ends.
  for (float e : {-1.f, 1.f}) {
    MB q = m;
    q.X = m.X * mAt({0, 0, 0}, e > 0 ? -PI / 2 : PI / 2);
    std::vector<vec4> open = {{-1.26f, WIN0 + .05f, -.58f, WIN1 + .02f}, {-.27f, WIN0, .27f, WIN1 + .06f}, {.58f, WIN0 + .05f, 1.26f, WIN1 + .02f}};
    q.st = S(y.wall, M_PLAIN, .55f);
    wall(q, L, -1, -W, W, F, C, open);
    q.st = S(y.trim, M_PLAIN, .6f);
    for (float w : {-.42f, .37f}) q.bbox({w, F, L - .02f}, {w + .05f, F + 1.95f, L}, 32 | 4);
    q.bbox({-.42f, F + 1.95f, L - .02f}, {.42f, F + 2.0f, L}, 32);
  }
  // The cab: a wall across and one along, with a door.
  const float x0 = P::CAB_X, z0 = P::CAB_Z;
  m.st = S(y.wall, M_PLAIN, .55f);
  m.quadFacing({x0, F, z0}, {x0, F, W}, {x0, C, W}, {x0, C, z0}, {-1, 0, 0});
  m.quadFacing({x0, F, z0}, {L, F, z0}, {L, C, z0}, {x0, C, z0}, {0, 0, -1});
  m.st = S(y.trim, M_PLAIN, .6f);
  m.bbox({x0 + .28f, F, z0 - .012f}, {x0 + .31f, F + 1.95f, z0}, 32 | 4);
  m.bbox({x0 + .96f, F, z0 - .012f}, {x0 + .99f, F + 1.95f, z0}, 32 | 4);
  m.bbox({x0 + .28f, F + 1.95f, z0 - .012f}, {x0 + .99f, F + 1.98f, z0}, 32);
  m.st = S(0x8e9296, M_METAL, .4f);
  m.bbox({x0 + .84f, F + .95f, z0 - .05f}, {x0 + .92f, F + .99f, z0 - .004f}, 32);
  decal(m, {x0 + .84f, F + 1.5f, z0 - .006f}, {-.42f, 0, 0}, {0, .14f, 0}, sCab, .1f);
  decal(m, {x0 - .006f, F + 1.05f, z0 + .12f}, {0, 0, .72f}, {0, .72f, 0}, sWay, .12f);
  // Benches of separate bucket seats.
  for (const P::Bench &b : P::benches()) {
    const int n = std::max(1, (int)((b.x1 - b.x0) / .45f));
    const float w = (b.x1 - b.x0) / n, e = b.side, back = e * W;
    m.st = S(0x6f7274, M_METAL, .5f);
    m.bbox({b.x0, F + .06f, std::min(back, back - e * .34f)}, {b.x1, F + .26f, std::max(back, back - e * .34f)}, e > 0 ? 32 : 16);
    for (int i = 0; i < n; i++) {
      const float u0 = b.x0 + w * i + .012f, u1 = u0 + w - .024f, f = back - e * P::SEAT_D, y0 = P::SEAT_Y;
      m.st = S(i % 3 == 1 ? y.seatB : y.seatA, M_PLAIN, .35f);
      const vec3 a{u0, y0, f}, b1{u1, y0, f}, c{u1, y0 - .035f, back - e * .14f}, d{u0, y0 - .035f, back - e * .14f};
      m.quadFacing(a, b1, c, d, {0, 1, 0});                                                                                                        // the seat
      m.quadFacing(d, c, {u1, y0 + .40f, back - e * .035f}, {u0, y0 + .40f, back - e * .035f}, {0, .2f, -e});                                     // its back
      m.quadFacing({u0, y0 + .40f, back - e * .035f}, {u1, y0 + .40f, back - e * .035f}, {u1, y0 + .40f, back}, {u0, y0 + .40f, back}, {0, 1, 0});  // the rim
      m.quadFacing({u0, y0 - .19f, f + e * .05f}, {u1, y0 - .19f, f + e * .05f}, b1, a, {0, 0, -e});                                               // the front
      for (float g : {-1.f, 1.f}) {
        const float u = g < 0 ? u0 : u1;
        m.quadFacing({u, y0 - .19f, f + e * .05f}, {u, y0, f}, {u, y0 - .035f, back - e * .14f}, {u, y0 - .19f, back - e * .14f}, {g, 0, 0});
      }
    }
    m.st = S(0xc4c8ca, M_METAL, .22f, 0, .5f);
    const float z = back - e * (P::SEAT_D + .03f);
    for (float x : {b.x0 - .03f, b.x1 + .03f}) {  // a pole at each end that is next to a door, with a low panel
      if (fabsf(x) > P::HL - .4f || (e > 0 && x > P::CAB_X - .1f)) continue;
      m.cyl({x, F, z}, {x, C, z}, .017f, .017f, 7, false);
      m.cyl({x, F + .92f, z}, {x, F + .92f, back}, .015f, .015f, 6, false);
    }
    const bool e0 = b.x0 < -P::HL + .4f, e1 = b.x1 > P::HL - .4f;  // at the end of the car the rail goes into the wall
    m.cyl({e0 ? -L : b.x0 - .03f, F + 1.86f, z}, {e1 ? L : b.x1 + .03f, F + 1.86f, z}, .016f, .016f, 7, false);
  }
  m.st = S(0xc4c8ca, M_METAL, .22f, 0, .5f);
  for (vec2 p : P::poles()) m.cyl({p.x, F, p.y}, {p.x, C, p.y}, .02f, .02f, 8, false);
}
// The leaves of a side that slide towards `way`, all at once. They run between the two skins of the wall.
void leaves(MB &m, int k, float way) {
  const float e = k ? 1.f : -1.f, out = e * (P::HW - .022f), in = e * (P::IW + .018f), F = P::FLOOR + .008f;
  for (float x : P::DOOR_X) {
    const float a = x, b = x + way * (P::DOOR_HW - .004f), lo = std::min(a, b), hi = std::max(a, b);
    const vec4 w{lo + .13f, WIN0 - .12f, hi - .13f, WIN1};
    m.st = S(0xa9adb1, M_METAL, .36f, 0, .35f);
    wall(m, out, e, lo, hi, F, P::DOOR_TOP, {w});
    m.st = S(0xb0b2b2, M_METAL, .5f, 0, .2f);
    wall(m, in, -e, lo, hi, F, P::DOOR_TOP, {w});
    m.st = S(0x1f2022, M_RUBBER, .8f);
    edges(m, w, std::min(in, out), std::max(in, out), true);
    m.quadFacing({x, F, in}, {x, F, out}, {x, P::DOOR_TOP, out}, {x, P::DOOR_TOP, in}, {-way, 0, 0});  // the rubber where they meet
    m.st = pane();
    const float g = (in + out) / 2;
    m.quadFacing({w.x, w.y, g}, {w.z, w.y, g}, {w.z, w.w, g}, {w.x, w.w, g}, {0, 0, e});
    decal(m, {k ? w.z : w.x, w.y - .22f, in - e * .003f}, {(w.z - w.x) * (k ? -1.f : 1.f), 0, 0}, {0, .15f, 0}, sSeat, .1f);
  }
}
}  // namespace

void paintTrains() {
  auto &A = gAtlas;
  const metro::Map &M = metro::map();
  sLine.assign(metro::lineDefs().size(), {});
  for (const metro::BuiltDef &b : metro::builtDefs()) {
    const metro::LineDef &l = metro::lineDefs()[b.line];
    if (l.form == metro::WALK || sLine[b.line].front.z != 0) continue;
    LineArt &a = sLine[b.line];
    std::vector<const metro::Stop *> st;
    for (const metro::Stop &q : M.stop)
      if (q.def->line == b.line && !(q.def->flags & metro::ST_CLOSED) && q.s > b.s0 && q.s < b.s1) st.push_back(&q);
    std::sort(st.begin(), st.end(), [](auto *x, auto *y) { return x->s < y->s; });
    a.front = A.add(128, 128, [&](Paint &p) {
      p.all(0x0c0d0e);
      p.disc(l.col, 64, 64, 54);
      p.text(l.letter, F_HELV, 78, 64, 64, 0xffffff);
    });
    a.side = A.add(512, 64, [&](Paint &p) {
      p.all(0x0c0d0e);
      p.disc(l.col, 34, 32, 26);
      p.text(l.letter, F_HELV, 38, 34, 32, 0xffffff);
      p.text(l.name, F_HELV, 30, 76, 32, 0xf2efe4, 425, -1);
    });
    a.strip = A.add(768, 100, [&](Paint &p) {  // every stop that is open, as dots along a line
      p.all(0xf1eee2);
      p.disc(l.col, 48, 50, 34);
      p.text(l.letter, F_HELV, 48, 48, 50, 0xffffff);
      const float x0 = 150, x1 = 690;
      p.fill(l.col, x0, 30, x1 - x0, 10);
      for (size_t i = 0; i < st.size(); i++) {
        const float x = lerp(x0, x1, st.size() > 1 ? (float)i / (st.size() - 1) : .5f);
        p.disc(0x111214, x, 35, 12);
        p.disc(0xffffff, x, 35, 7);
        p.text(st[i]->def->name, F_HELV, 26, x, 70, 0x111214, 130);
      }
    });
  }
  auto ad = [&](int i, unsigned bg, unsigned fg, unsigned hot, const char *big, const char *small, const char *font) {
    sAd[i] = A.add(400, 130, [&](Paint &p) {
      p.all(bg);
      p.fill(hot, 0, 0, 400, 30);
      p.disc(hot, 352, 82, 34);
      p.disc(bg, 352, 82, 22);
      p.text(big, font, 42, 18, 84, fg, 300, -1);
      p.text(small, F_HELV, 17, 18, 15, bg, 364, -1);
    });
  };
  ad(0, 0xf0e4c0, 0x9a1f1c, 0x9a1f1c, "ZIP COLA", "THE LAST STOP FOR THIRST", F_BRUSH);
  ad(1, 0x12304a, 0xf4f1e6, 0xe0a21a, "NIGHT SCHOOL", "ACCOUNTING * ENGLISH * TV REPAIR", F_HELV);
  ad(2, 0xe8e6de, 0x1c1c1c, 0x2f7a4a, "DR. MOLE, FEET", "CORNS GONE BY FRIDAY - 34 ST", F_COND);
  ad(3, 0x2a1c34, 0xf0c94a, 0xb0402c, "INJURED?", "CALL FINE & DANDY, ATTORNEYS", F_IMPACT);
  ad(4, 0xf4f1e6, 0x23407a, 0x23407a, "NEEDLE DROP", "RECORDS BOUGHT AND SOLD - 50 ST", F_FUTURA);
  ad(5, 0xd8482a, 0xffffff, 0x1b1b1b, "PAGERS $29", "NO CONTRACT. NO QUESTIONS.", F_COND);
  sDoor = A.add(512, 64, [&](Paint &p) {
    p.all(0x18191b);
    p.text("DO NOT HOLD DOORS", F_HELV, 30, 256, 32, 0xf2efe4, 480);
  });
  sSeat = A.add(256, 96, [&](Paint &p) {
    p.all(0xb01f1c);
    p.text("DO NOT LEAN", F_HELV, 30, 128, 62, 0xffffff, 240);
    p.text("ON DOOR", F_HELV, 30, 128, 30, 0xffffff, 240);
  });
  sCab = A.add(256, 84, [&](Paint &p) {
    p.all(0x18191b);
    p.text("NO ADMITTANCE", F_HELV, 26, 128, 42, 0xf2efe4, 240);
  });
  sWay = A.add(256, 256, [&](Paint &p) {  // what is forbidden, and the way out
    p.all(0xf1eee2);
    p.fill(0x18191b, 0, 204, 256, 52);
    p.text("RULES OF RIDING", F_HELV, 23, 128, 230, 0xffffff, 240);
    const char *s[] = {"NO SMOKING", "NO SPITTING", "NO RADIOS", "NO BICYCLES 8-10 AM", "FINE $50"};
    for (int i = 0; i < 5; i++) p.text(s[i], F_HELV, 19, 20, 180 - i * 36.f, i == 4 ? 0xb01f1c : 0x18191b, 220, -1);
  });
}

static void buildTrains() {
  art.ready = true;
  Mesh w;
  auto upload = [&](GpuMesh &g, auto &&f) {
    w.clear();
    MB m(&w);
    f(m);
    g.upload(w);
  };
  for (int i = 0; i < 2; i++)
    upload(art.body[i], [&](MB &m) {
      shell(m);
      below(m);
      room(m, INSIDE[i]);
    });
  for (int k = 0; k < 2; k++)
    for (int j = 0; j < 2; j++) upload(art.leaf[k][j], [&](MB &m) { leaves(m, k, j ? 1.f : -1.f); });
  auto lamps = [&](MB &m, vec3 c, float y, float r) {
    for (float z : {-1.08f, 1.08f}) {
      m.st = S(0x2a2c2e, M_METAL, .5f);
      m.cyl({P::HL, y, z}, {P::HL + .05f, y, z}, r + .03f, r + .03f, 14, false);
      m.st = S(c, M_GLOW, .3f, .95f);
      m.cyl({P::HL, y, z}, {P::HL + .035f, y, z}, r, r, 14);
    }
  };
  upload(art.head, [&](MB &m) { lamps(m, {1, .96f, .84f}, 1.32f, .10f); });
  upload(art.tail, [&](MB &m) { lamps(m, {1, .08f, .05f}, 1.62f, .07f); });
  upload(art.stairs, [&](MB &m) {
    using namespace metro;
    for (int i = -1; i < (int)roundf((MEZZ_Y - DEEP - PLAT_H) / BELT_RISE) - 1; i++) {
      const float x = i * BELT_TREAD, y = i * BELT_RISE;
      m.st = S(0x8c9092, M_METAL, .4f, 0, .5f);
      m.bbox({x, y, -BELT_HW + .01f}, {x + BELT_TREAD, y + BELT_RISE, BELT_HW - .01f}, 2 | 4 | 48);
      m.st = S(0x2a2b2d, M_METAL, .6f);
      for (int k = 0; k < 9; k++) m.quad({x + .05f, y + BELT_RISE + .004f, -.42f + k * .1f + .03f}, {x + BELT_TREAD, y + BELT_RISE + .004f, -.42f + k * .1f + .03f}, {x + BELT_TREAD, y + BELT_RISE + .004f, -.42f + k * .1f}, {x + .05f, y + BELT_RISE + .004f, -.42f + k * .1f});
      m.st = S(0xd8a61c, M_PAINT, .6f);
      m.quad({x, y + BELT_RISE + .004f, .48f}, {x + .04f, y + BELT_RISE + .004f, .48f}, {x + .04f, y + BELT_RISE + .004f, -.48f}, {x, y + BELT_RISE + .004f, -.48f});
    }
  });
  art.sign.resize(sLine.size());
  for (size_t i = 0; i < sLine.size(); i++) {
    if (sLine[i].front.z == 0) continue;
    upload(art.sign[i], [&](MB &m) {
      const LineArt &a = sLine[i];
      for (float e : {-1.f, 1.f}) decal(m, {e * (P::HL + .02f), P::DOOR_TOP - .06f, e * .19f}, {0, 0, -e * .38f}, {0, .38f, 0}, a.front, .55f);
      for (int k = 0; k < 2; k++) {
        const float e = k ? 1.f : -1.f, z = e * (P::HW + .004f), t = e * (P::IW - .02f);
        for (float x : {-4.4f, 4.4f}) decal(m, {x - e * .62f, WIN1 + .07f, z}, {e * 1.24f, 0, 0}, {0, .155f, 0}, a.side, .55f);
        for (float x : P::DOOR_X) {  // the strip map beside each door
          const float u = x + (x < 0 ? 1.f : -1.f) * (P::DOOR_HW + .36f);
          decal(m, {u + e * .33f, WIN0 + .28f, t}, {-e * .66f, 0, 0}, {0, .086f, 0}, a.strip, .15f);
        }
      }
    });
  }
}

void Metro::draw(const Snap &s, const View &v) {
  if (train.empty() || !metro::layers(v.eye).under) return;
  if (!art.ready) buildTrains();
  const metro::Map &M = metro::map();
  for (const metro::Parked &q : metro::parked()) {  // dark and shut, in the yard
    const float y = M.frame(metro::LN_A, q.s).p.y, o = metro::YARD_TRACK[q.track];
    const vec3 p = M.world(metro::LN_A, q.s, o, y), d = M.frame(metro::LN_A, q.s).d;
    if (!metro::inside(p + vec3{0, 1, 0}) || len(p - v.eye) > 170) continue;
    const mat4 X = mTrans(p) * mQuat(qaxis({0, 1, 0}, -(atan2f(d.z, d.x) + (q.turned ? PI : 0))));
    R.inst(&art.body[q.paint & 1], X);
    for (int k = 0; k < 2; k++)
      for (int j = 0; j < 2; j++) R.inst(&art.leaf[k][j], X);
    if (art.sign[metro::LN_A].n) R.inst(&art.sign[metro::LN_A], X);
  }
  for (const metro::Space &q : M.space) {
    if (q.kind != metro::SP_ESCALATOR || !q.built) continue;
    const bool up = q.yb > q.ya;
    const float foot = up ? q.s0 + metro::BELT_END : q.s1 - metro::BELT_END, lo = std::min(q.ya, q.yb);
    if (len(M.world(q.line, (q.s0 + q.s1) / 2, 0, lo + 4) - v.eye) > 75) continue;
    const vec3 d = M.frame(q.line, foot).d * (up ? 1.f : -1.f);
    for (float o : {-metro::BELT_O, metro::BELT_O}) {
      const float on = fmodf(gTime * metro::BELT_V / sqrtf(metro::BELT_TREAD * metro::BELT_TREAD + metro::BELT_RISE * metro::BELT_RISE), 1.f), f = metro::beltWay(q, o) > 0 ? on : 1 - on;
      R.inst(&art.stairs, mTrans(M.world(q.line, foot, o, lo) + d * (f * metro::BELT_TREAD) + vec3{0, f * metro::BELT_RISE, 0}) * mQuat(qaxis({0, 1, 0}, -atan2f(d.z, d.x))));
    }
  }
  for (const TrainS &t : s.train) {
    if (t.id < 0) continue;
    for (int c = 0; c < CARS; c++) {
      const CarPose q = pose(t, c);
      const float d = len(q.p - v.eye);
      if (d > 330) continue;
      const mat4 X = mTrans(q.p) * mQuat(qaxis({0, 1, 0}, -q.yaw));
      R.inst(&art.body[t.paint & 1], X);
      for (int k = 0; k < 2; k++)
        for (int j = 0; j < 2; j++) {
          const float open = smooth(0, 1, t.door[k ^ (c & 1)]) * P::SLIDE;
          R.inst(&art.leaf[k][j], X * mTrans({j ? open : -open, 0, 0}));
        }
      if (d < 120 && art.sign[t.line].n) R.inst(&art.sign[t.line], X);
      const bool first = c == (t.ahead > 0 ? 0 : CARS - 1), last = c == (t.ahead > 0 ? CARS - 1 : 0);
      if (first) R.inst(&art.head, X);
      if (last) R.inst(&art.tail, X);
      auto light = [&](vec3 p, vec3 col, float r, vec3 dir = {0, 0, 0}, float cone = 0) {
        R.light(q.world(p), col, r, dir.x == 0 && dir.z == 0 ? vec3{0, 0, 0} : q.turn(dir), cone);
        R.lights.back().deep = true;
      };
      if (d < 46)
        for (float x : {-6.f, 0.f, 6.f}) light({x, P::CEIL - .5f, 0}, vec3{.96f, 1.f, .90f} * 1.15f, 6.2f);
      else if (d < 110)
        light({0, P::CEIL - .5f, 0}, vec3{.96f, 1.f, .90f} * 1.2f, 9);
      if (first && d < 200) light({P::HL + .4f, 1.5f, 0}, vec3{1.f, .94f, .80f} * 2.6f, 42, {1, -.05f, 0}, .88f);
      if (last && d < 60) light({P::HL + .5f, 1.6f, 0}, vec3{1.f, .07f, .04f} * .35f, 5);
    }
  }
}
