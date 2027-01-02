#pragma once
#include "core/core.h"

// ============================================================================
//  5. THE WORLD — shared data types
//     Shared between the Kit builder (world_kit.cpp) and the rest of the game.
// ============================================================================

enum Surf { SF_ASPHALT, SF_CONCRETE, SF_WOOD, SF_METAL, SF_BRICK, SF_GRASS, SF_DIRT, SF_WATER, SF_SAND };
inline bool softGround(int s) { return s == SF_GRASS || s == SF_DIRT || s == SF_SAND; }
enum SolidType { SOL_BOX, SOL_WEDGE, SOL_QUARTER, SOL_CYL, SOL_POLY };
constexpr uint8_t SOL_TRIM = 4;  // in Solid::bldFlags
constexpr uint8_t SOL_TRAIN = 8;  // a car of the metro
struct Solid {
  SolidType t;
  float cx, cz, hx, hz, cs, sn, y0, ya, yb, R;
  int surf;
  bool thin;
  int prop = -1, np = 0;
  uint32_t wallCol = 0;  // packed 0xRRGGBB building wall color when > 0
  float wallG = 0.f;     // ground-floor storefront height (world Y) when > 0
  uint8_t bldFlags = 0;  // bit 0: building facade solid, bit 1: glass curtain-wall tower, SOL_TRIM: see Kit::trimSolid
  int structure = -1;    // Stable within a generated tile, even after cutting a solid into several prisms.
  int16_t blockId = -1;  // gMap.block index for collapsible BK_CITY lots (-1 outside ordinary city lots)
  int16_t lotIdx = -1;   // index into Kit::plan(block)
  int8_t tierIdx = -1;   // setback tier index within Lot
  vec2 pt[6];  // wedge/quarter rise along local +x from ya to yb. poly: convex outline pt[0..np) around (cx, cz), wound so the inside is on the left of each
               // edge in (x, z). prop: index into World::prop, or -1
  float edge(float u, float v,
             vec2 *n = nullptr) const {  // poly only: signed distance to the outline, negative inside, and the outward normal of the nearest side
    float d = -1e9f;
    for (int i = 0; i < np; i++) {
      vec2 a = pt[i], e = norm(pt[(i + 1) % np] - a), o{e.y, -e.x};
      float q = (u - a.x) * o.x + (v - a.y) * o.y;
      if (q > d) {
        d = q;
        if (n) *n = o;
      }
    }
    return d;
  }
  bool local(float x, float z, float &u, float &v, float pad = 0) const {
    float dx = x - cx, dz = z - cz;
    if (t == SOL_POLY) {
      u = dx;
      v = dz;
      return fabsf(dx) <= hx + pad && fabsf(dz) <= hz + pad && edge(u, v) <= pad;
    }
    u = dx * cs + dz * sn;
    v = -dx * sn + dz * cs;
    if (t == SOL_CYL) return u * u + v * v <= (hx + pad) * (hx + pad);
    return fabsf(u) <= hx + pad && fabsf(v) <= hz + pad;
  }
  float top(float u, float *slope = nullptr) const {
    if (t == SOL_BOX || t == SOL_CYL || t == SOL_POLY) {
      if (slope) *slope = 0;
      return yb;
    }
    float s = clampf(u + hx, 0, 2 * hx), H = yb - ya;
    if (t == SOL_WEDGE) {
      if (slope) *slope = H / (2 * hx);
      return ya + H * s / (2 * hx);
    }
    float q = sqrtf(std::max(R * R - s * s, 1e-4f));
    if (slope) *slope = s / q;
    return ya + R - q;
  }
  vec2 reach() const {
    return t == SOL_CYL ? vec2{hx, hx} : t == SOL_POLY ? vec2{hx, hz} : vec2{fabsf(cs) * hx + fabsf(sn) * hz, fabsf(sn) * hx + fabsf(cs) * hz};
  }  // half extents on the map
  // Pushes a circle at (x, z) out of the footprint. Returns false when it does not touch.
  bool push(float x, float z, float r, vec2 &w) const {
    float u, v;
    if (!local(x, z, u, v, r)) return false;
    vec2 p{0, 0};
    if (t == SOL_POLY) {
      vec2 n;
      float d = edge(u, v, &n);
      w = n * (r - d);
      return true;
    }
    if (t == SOL_CYL) {
      float l = sqrtf(u * u + v * v);
      if (l < 1e-4f)
        p = {r + hx, 0};
      else {
        float k = (hx + r - l) / l;
        p = {u * k, v * k};
      }
    } else {
      float cu = clampf(u, -hx, hx), cv = clampf(v, -hz, hz), du = u - cu, dv = v - cv, l = sqrtf(du * du + dv * dv);
      if (l > 1e-5f) {
        if (l >= r) return false;
        float k = (r - l) / l;
        p = {du * k, dv * k};
      } else {
        float px = hx - fabsf(u), pz = hz - fabsf(v);
        if (t != SOL_BOX) px = u > 0 ? px : 1e9f;
        if (px < pz)
          p = {sgn(u) * (px + r), 0};
        else
          p = {0, sgn(v) * (pz + r)};
      }  // centre is inside: leave through the nearest face
    }
    w = {p.x * cs - p.y * sn, p.x * sn + p.y * cs};
    return true;
  }
  // Entry distance of a ray, or best when it misses.
  float hit(vec3 o, vec3 d, float best) const {
    float ox = o.x - cx, oz = o.z - cz, t0 = 0, t1 = best;
    auto slab = [&](float p, float q, float a, float b) {
      if (fabsf(q) < 1e-6f) {
        if (p < a || p > b) t1 = -1;
        return;
      }
      float x = (a - p) / q, y = (b - p) / q;
      if (x > y) std::swap(x, y);
      t0 = std::max(t0, x);
      t1 = std::min(t1, y);
    };
    slab(o.y, d.y, y0, std::max(ya, yb));
    if (t == SOL_POLY) {
      for (int i = 0; i < np && t0 <= t1; i++) {
        vec2 a = pt[i], e = norm(pt[(i + 1) % np] - a), n{e.y, -e.x};
        float p = (ox - a.x) * n.x + (oz - a.y) * n.y, q = d.x * n.x + d.z * n.y;
        if (fabsf(q) < 1e-7f) {
          if (p > 0) return best;
        } else if (q < 0)
          t0 = std::max(t0, -p / q);
        else
          t1 = std::min(t1, -p / q);
      }
      return t0 <= t1 && t0 < best ? t0 : best;
    }
    float u = ox * cs + oz * sn, v = -ox * sn + oz * cs, du = d.x * cs + d.z * sn, dv = -d.x * sn + d.z * cs, h = t == SOL_CYL ? hx : hz;
    slab(u, du, -hx, hx);
    slab(v, dv, -h, h);
    if (t0 > t1 || t0 >= best) return best;
    if (t == SOL_WEDGE || t == SOL_QUARTER) {
      for (int i = 0; i <= 12; i++) {
        float q = lerp(t0, t1, i / 12.f);
        if (o.y + d.y * q < top(u + du * q) - .02f) return std::min(best, q);
      }
      return best;
    }
    return t0;
  }
};
struct Rail {
  std::vector<vec3> p;
  std::vector<float> d;
  bool closed = false;
  int surf = SF_METAL;
  const char *name = nullptr;
  float total = 0;
  int side = 0;
  float in = .3f;  // side: which side (+1 right of p0->p1) has a top surface; in: how far onto it the edge still catches a board
  void finish() {
    if (closed) p.push_back(p[0]);
    d.assign(p.size(), 0);
    for (size_t i = 1; i < p.size(); i++) d[i] = d[i - 1] + len(p[i] - p[i - 1]);
    total = d.back();
  }
  vec3 at(float s, vec3 *dir = nullptr) const {
    if (closed) {
      s = fmodf(s, total);
      if (s < 0) s += total;
    } else
      s = clampf(s, 0, total);
    size_t i = 1;
    while (i + 1 < p.size() && d[i] < s) i++;
    vec3 v = p[i] - p[i - 1];
    float L = d[i] - d[i - 1];
    if (dir) *dir = norm(v);
    return p[i - 1] + v * (L > 0 ? (s - d[i - 1]) / L : 0);
  }
};
struct Ground {
  float y;
  vec3 n;
  int surf;
  int id;
};  // id: solid index, or -1 for the land itself
struct Emitter {
  int kind;
  vec3 p;
};  // 0 hydrant, 1 fountain, 2 steam, 3 food cart smoke, 4 plain fountain plume, 5 lantern, 6 street lamp bulb
struct Shop {
  const char *name, *sub;
  unsigned bg, fg, trim;
  const char *font;
  int awning;
  const char *neon;
  unsigned neonCol;
  char interior = 's';
  int district = -1; // -1 for citywide shops
  int display = -1;  // existing window illustration, or -1 to show the furnished room
};

// Street furniture that repeats is drawn as instances and can be knocked flying. The prototypes are built at the origin, facing +x, once at start-up.
enum PropKind {
  PR_LAMP,
  PR_SIGNAL,
  PR_HYDRANT,
  PR_MAILBOX,
  PR_NEWSBOX,
  PR_TRASH,
  PR_PHONE,
  PR_METER,
  PR_CONE,
  PR_SAWHORSE,
  PR_BENCH,
  PR_TREE_A,
  PR_TREE_B,
  PR_TREE_C,
  PR_SHELTER,
  PR_DUMPSTER,
  PR_JERSEY,
  PR_BIKERACK,
  PR_HOTDOG,
  PR_AFRAME,
  PR_GARBAGE,
  PR_SIGNPOST,
  PR_SIGNAL_B,
  PR_SIGPOLE,
  PR_NEWS2,
  PR_NEWS3,
  PR_NEWS4,
  PR_SHED,
  PR_NEWSSTAND,
  PR_CART,
  PR_PLANTER,
  PR_TOLLARM,
  PR_FENCE_LO,
  PR_FENCE_MD,
  PR_FENCE_HI,
  PR_BACKSTOP,
  PR_PICKET,
  PR_WOOD_FENCE,
  PR_HOARDING,
  PR_IRON_FENCE,
  PR_IRON_FENCE_HI,
  PR_STOOP_RAIL,
  PR_RIVER_RAIL,
  PR_CLIFF_RAIL,
  PR_TIMBER_RAIL,
  PR_ORANGE_BARRIER,
  PR_BOLLARD,
  PR_TOLL_BOLLARD,
  PR_LANTERN,
  PR_ROOF_POLE,
  PR_FLOOD_POLE,
  PR_PRECINCT_LAMP,
  PR_STOPSIGN,
  PR_ROADSIGN,
  PR_CLOSEDSIGN,
  PR_STEAMSTACK,
  PR_BOX_PLANTER,
  PR_PARKSIGN,
  PR_PARKBOOTH,
  PR_PICNIC,
  PR_CAFE_TABLE,
  PR_CAFE_UMBRELLA,
  PR_CHAIR,
  PR_GUMBALL,
  PR_COUCH,
  PR_CDTABLE,
  PR_FRUITSTAND,
  PR_CRATES,
  PR_HOOP,
  PR_MAPBOARD,
  PR_BLEACHER,
  PR_BINOCULARS,
  PR_CRASHBARREL,
  PR_TIREWALL,
  PR_GASPUMP,
  PR_WATER_TOWER,
  PR_ROOF_BOARD_0,
  PR_ROOF_BOARD_1,
  PR_ROOF_BOARD_2,
  PR_ROOF_BOARD_3,
  PR_ROOF_BOARD_4,
  PR_ROOF_BOARD_5,
  PR_ROOF_HVAC,
  PR_TREE_OLIVE,
  PR_TREE_RUSSET,
  PR_TREE_LATE,
  PR_GARMENT_RACK,
  PR_SHIPMENT,
  PR_NEWS_BUNDLES,
  PR_COUNT
};
struct StreetTree {
  unsigned color;
  float height, spread;
  int seed, cards;
};
static inline const StreetTree *streetTree(int kind) {
  static constexpr StreetTree trees[] = {
      {0xb7a52a, 7.5f, 1.f, 31, 430}, {0xd99a1e, 7.f, 1.f, 32, 430}, {0xc8761c, 8.2f, 1.f, 33, 430},
      {0x898236, 7.8f, .84f, 61, 410}, {0xaa5024, 6.9f, 1.17f, 62, 420}, {0xb17a32, 8.1f, 1.04f, 63, 180}};
  if (kind >= PR_TREE_A && kind <= PR_TREE_C) return &trees[kind - PR_TREE_A];
  if (kind >= PR_TREE_OLIVE && kind <= PR_TREE_LATE) return &trees[3 + kind - PR_TREE_OLIVE];
  return nullptr;
}
struct Prop {
  int kind;
  vec3 p;
  float yaw;
  bool broken = false;
  float brokenAt = 0;
  int sol0 = 0, nsol = 0, rail0 = 0, nrail = 0;
};
struct PropDef {
  const char *name;
  float mass, r, h;
  bool solid;
  vec3 boxH = {0, 0, 0};  // optional explicit debris half-extents (0 => derive from r, h)
  bool noSettle = false;  // placed flush to walls/curbs/islands; skip settle() rejection
  bool farDraw = false;   // keep drawing out to 210m even when h < 1.6m
};  // mass in kg; 0 = will not move. r, h: rough radius and height
static const PropDef PROPS[PR_COUNT] = {
    {"LAMP POST", 90, .12f, 7.2f, true},
    {"SIGNAL", 120, .14f, 5, true},
    {"HYDRANT", 80, .2f, .8f, true},
    {"MAILBOX", 70, .3f, 1.3f, true},
    {"NEWS BOX", 28, .28f, 1.1f, true},
    {"TRASH CAN", 18, .33f, .95f, true},
    {"PAY PHONE", 60, .4f, 2.1f, true},
    {"METER", 14, .08f, 1.4f, true},
    {"CONE", 3, .18f, .7f, true},
    {"BARRICADE", 12, .6f, 1.1f, true},
    {"BENCH", 55, .9f, .9f, true},
    {"TREE", 0, .2f, 7, true},
    {"TREE", 0, .2f, 7, true},
    {"TREE", 0, .2f, 7, true},
    {"BUS SHELTER", 260, 1.8f, 2.6f, true, {2.05f, 1.3f, .75f}},
    {"DUMPSTER", 400, 1.2f, 1.4f, true},
    {"BARRIER", 0, 2, .85f, true},
    {"BIKE RACK", 40, 1, .9f, true},
    {"FOOD CART", 180, 1, 2.2f, true},
    {"SIGN BOARD", 9, .4f, 1, true},
    {"GARBAGE", 20, .6f, .6f, false},
    {"SIGN POST", 16, .06f, 2.6f, true},
    {"SIGNAL", 120, .14f, 5, true},
    {"SIGNAL", 70, .1f, 3.6f, true},
    {"NEWS BOX", 28, .28f, 1.1f, true},
    {"NEWS BOX", 28, .28f, 1.1f, true},
    {"NEWS BOX", 28, .28f, 1.1f, true},
    {"SCAFFOLD", 160, 1.6f, 3.5f, true, {0, 0, 0}, true},
    {"NEWSSTAND", 0, 2, 2.6f, true},
    {"FOOD CART", 260, 1.2f, 2.3f, true},
    {"PLANTER", 90, .5f, 1.1f, true},
    {"TOLL ARM", 9, 1.6f, 1.2f, true, {0, 0, 0}, true},
    {"CHAIN FENCE", 22, 1.5f, 1.25f, true, {1.5f, .63f, .07f}, true, true},
    {"CHAIN FENCE", 32, 1.5f, 2.2f, true, {1.5f, 1.1f, .07f}, true, true},
    {"CHAIN FENCE", 42, 1.5f, 3.1f, true, {1.5f, 1.55f, .07f}, true, true},
    {"BACKSTOP", 65, 1.5f, 4.6f, true, {1.5f, 2.3f, .08f}, true, true},
    {"PICKET FENCE", 14, 1.0f, .95f, true, {1.0f, .48f, .06f}, true, true},
    {"WOOD FENCE", 35, 1.5f, 1.9f, true, {1.5f, .95f, .06f}, true, true},
    {"HOARDING", 55, 1.5f, 2.5f, true, {1.5f, 1.25f, .08f}, true, true},
    {"IRON FENCE", 48, 1.5f, 1.25f, true, {1.5f, .63f, .08f}, true, true},
    {"IRON FENCE", 72, 1.5f, 2.2f, true, {1.5f, 1.1f, .08f}, true, true},
    {"STOOP RAILING", 65, 1.3f, 1.0f, true, {1.3f, .5f, .46f}, true, true},
    {"RIVER RAILING", 45, 1.25f, 1.05f, true, {1.25f, .53f, .07f}, true, true},
    {"CLIFF RAILING", 45, 1.25f, 1.05f, true, {1.25f, .53f, .07f}, true, true},
    {"TIMBER RAIL", 40, 1.3f, .42f, true, {1.3f, .21f, .12f}, true, true},
    {"WORK BARRIER", 45, 1.5f, .8f, true, {1.5f, .4f, .28f}, true, false},
    {"BOLLARD", 55, .12f, 1.05f, true, {.12f, .52f, .12f}, true, false},
    {"TOLL BOLLARD", 120, .3f, 1.0f, true, {.3f, .5f, .3f}, true, false},
    {"PARK LANTERN", 65, .12f, 3.7f, true, {.14f, 1.85f, .14f}, true, true},
    {"LIGHT POLE", 85, .12f, 6.0f, true, {.15f, 3.0f, .15f}, true, true},
    {"FLOODLIGHT", 110, .15f, 8.0f, true, {.18f, 4.0f, .18f}, true, true},
    {"GLOBE LAMP", 60, .16f, 3.0f, true, {.18f, 1.5f, .18f}, true, true},
    {"STOP SIGN", 16, .08f, 2.6f, true, {.12f, 1.3f, .12f}, true, false},
    {"ROAD SIGN", 12, .45f, 1.86f, true, {.18f, .93f, .45f}, true, false},
    {"CLOSED SIGN", 24, 1.3f, 2.0f, true, {1.3f, 1.0f, .12f}, true, false},
    {"STEAM STACK", 50, .3f, 2.94f, true, {.32f, 1.47f, .32f}, true, false},
    {"PLANTER BOX", 75, .35f, 1.2f, true, {.32f, .55f, .32f}, true, false},
    {"PARK SIGN", 110, .15f, 7.2f, true, {.22f, 3.6f, .55f}, true, true},
    {"PARKING BOOTH", 240, 1.0f, 2.6f, true, {.9f, 1.3f, .9f}, true, true},
    {"PICNIC TABLE", 65, 1.0f, .8f, true, {1.0f, .4f, .86f}, true, false},
    {"CAFE TABLE", 14, .42f, .73f, true, {.42f, .37f, .42f}, true, false},
    {"UMBRELLA TABLE", 24, .5f, 2.55f, true, {.65f, 1.25f, .65f}, true, false},
    {"CAFE CHAIR", 5, .25f, .88f, true, {.24f, .44f, .22f}, true, false},
    {"GUMBALL", 22, .16f, 1.26f, true, {.16f, .63f, .16f}, true, false},
    {"COUCH", 50, 1.1f, .92f, true, {1.14f, .46f, .47f}, true, false},
    {"STREET TABLE", 18, .95f, .79f, true, {.96f, .4f, .37f}, true, false},
    {"FRUIT STAND", 55, 1.3f, 1.1f, true, {1.3f, .55f, .37f}, true, false},
    {"MILK CRATES", 8, .42f, .65f, true, {.42f, .32f, .24f}, true, false},
    {"BASKETBALL HOOP", 95, .14f, 3.6f, true, {.2f, 1.8f, .6f}, true, true},
    {"PARK MAP", 75, 1.7f, 2.7f, true, {1.7f, 1.35f, .14f}, true, true},
    {"BLEACHERS", 220, 3.0f, 1.26f, true, {4.0f, .63f, .98f}, true, true},
    {"BINOCULARS", 35, .2f, 1.5f, true, {.2f, .75f, .2f}, true, false},
    {"CRASH BARREL", 28, .34f, 1.0f, true, {.34f, .5f, .34f}, true, false},
    {"TIRE WALL", 65, 1.65f, .51f, true, {1.65f, .26f, .34f}, true, false},
    {"GAS PUMP", 95, .42f, 1.9f, true, {.42f, .95f, .26f}, true, false},
    {"WATER TOWER", 380, 1.65f, 7.9f, true, {1.75f, 3.95f, 1.75f}, true, true},
    {"BILLBOARD", 320, 4.6f, 6.2f, true, {4.6f, 2.3f, .45f}, true, true},
    {"BILLBOARD", 320, 4.6f, 6.2f, true, {4.6f, 2.3f, .45f}, true, true},
    {"BILLBOARD", 320, 4.6f, 6.2f, true, {4.6f, 2.3f, .45f}, true, true},
    {"BILLBOARD", 320, 4.6f, 6.2f, true, {4.6f, 2.3f, .45f}, true, true},
    {"BILLBOARD", 320, 4.6f, 6.2f, true, {4.6f, 2.3f, .45f}, true, true},
    {"BILLBOARD", 320, 4.6f, 6.2f, true, {4.6f, 2.3f, .45f}, true, true},
    {"ROOF HVAC", 180, 1.1f, 1.3f, true, {1.1f, .65f, .85f}, true, true},
    {"TREE", 0, .2f, 7, true},
    {"TREE", 0, .2f, 7, true},
    {"TREE", 0, .2f, 7, true},
    {"GARMENT RACK", 20, .6f, .6f, false},
    {"SHIPMENT", 20, .6f, .6f, false},
    {"NEWSPAPERS", 20, .6f, .6f, false},
};

// Plain-data structs shared between Kit (world_kit.cpp) and external callers.
struct KitSignalHead {
  vec3 p, n;
  int phase;
  bool walk;
  vec3 post;
};
struct KitSpot {
  vec3 p;
  float yaw;
  int want;
};
struct KitItem {
  int kind;
  vec3 p;
  float yaw;
};
struct KitCut {
  float s0, s1;
};
enum KitUse {
  US_TENEMENT,
  US_BROWNSTONE,
  US_LOFT,
  US_PREWAR,
  US_POSTWAR,
  US_HOTEL,
  US_OFFICE,
  US_SLAB,
  US_THEATRE,
  US_GARAGE,
  US_BANK,
  US_RETAIL,
  US_SITE,
  US_PARKING,
  US_POCKET,
  US_SHED,
  US_FIRE
};
enum KitFace { FC_PARTY, FC_REAR, FC_STREET, FC_AVENUE };
struct KitTier {
  Poly p;
  std::vector<uint8_t> face;
  float y0, y1;
};
struct KitLot {
  Poly p;
  std::vector<uint8_t> face;
  int use, floors, seed, style;
  float G, F, H;
  unsigned wall, trim;
  Mat mat;
  std::vector<KitTier> tier;
  bool corner, main;
};
struct KitStreet {
  std::vector<KitItem> item;
  std::vector<KitSpot> spot;
  std::vector<std::vector<KitCut>> cut;
};
struct KitWay {
  float w;
  bool road;
  std::vector<vec2> p;
};

// Something in a room that can be shot or blown to pieces by itself: a column, a stand, a lamp. Whole and wreck lie in the mesh of the tile next to each other,
// one of them with all its points in one place. So breaking it costs one small copy into the buffer and no new tile.
enum FitKind : uint8_t { FIT_COLUMN, FIT_POST, FIT_STAND, FIT_BENCH, FIT_SIGN, FIT_LAMP, FIT_FENCE, FIT_GATE, FIT_MACHINE, FIT_BOOTH, FIT_N };
inline constexpr float FIT_HP[FIT_N] = {9, 11, 2.6f, 2.2f, .5f, .05f, 2.4f, 3.5f, 2.f, 3.5f};  // what each of them stands; a pistol shot is about .35
struct Fitting {
  struct Part {
    Mesh mesh;
    uint32_t v0 = 0;  // its first vertex in the mesh of the tile
  };
  FitKind kind = FIT_STAND;
  bool down = false, out = false;  // down: broken; out: the picture shows the wreck (in a replay it may still stand)
  float hp = 1, at = 0;            // at: when it broke
  vec3 c, h;                       // the box round it
  uint32_t tint = 0x909090;        // of the dust and crumbs
  Part whole, glass, wreck;
  int sol0 = 0, nsol = 0, light0 = 0, nlight = 0;
  std::vector<Solid> solid;        // as they were, for mending it
  std::vector<Light> light;
  std::vector<std::pair<int, Rail>> rail;
};
// What of a mesh lies between two heights, cut clean. both: seen from inside too.
Mesh slabOf(const Mesh &m, float y0, float y1, bool both = false);

// Immutable by value while the streaming workers clip a tile. IDs never refer
// to transient World::sol slots. A cut is a detached bay or bridge section.
struct FractureCut {
  vec3 lo, hi;
  int structure = -1, id = 0;
  bool bridge = false;
  vec3 kick;
  vec2 corners[4], inward[4];
  void footprint(vec2 a, vec2 b, vec2 c, vec2 d) {
    corners[0] = a;
    corners[1] = b;
    corners[2] = c;
    corners[3] = d;
    lo.x = hi.x = a.x;
    lo.z = hi.z = a.y;
    for (int j = 0; j < 4; j++) {
      vec2 p = corners[j], e = norm(corners[(j + 1) % 4] - p);
      inward[j] = {-e.y, e.x};
      lo.x = std::min(lo.x, p.x);
      hi.x = std::max(hi.x, p.x);
      lo.z = std::min(lo.z, p.y);
      hi.z = std::max(hi.z, p.y);
    }
  }
  float distance(vec3 p, int j) const {
    if (j == 4) return p.y - lo.y;
    if (j == 5) return hi.y - p.y;
    return dot(vec2{p.x, p.z} - corners[j], inward[j]);
  }
  bool contains(vec3 p) const {
    for (int j = 0; j < 6; j++)
      if (distance(p, j) < -.001f) return false;
    return true;
  }
};
struct DamageSnapshot {
  std::vector<FractureCut> cuts;
  bool empty() const { return cuts.empty(); }
};

// One set of sampled paths for rendering, the pedestrian graph and the map.
// The carriage drive joins Seventh to Fifth. Footpaths branch to the two
// esplanades, the lookout, the lantern and the fishing pier.
inline const std::vector<KitWay> &coastalWays() {
  static const std::vector<KitWay> ways = [] {
    std::vector<KitWay> out;
    auto curve = [&](float width, bool road, std::vector<vec2> p) {
      KitWay w{width, road, {}};
      for (int i = 0; i + 1 < (int)p.size(); i++) {
        vec2 a = p[std::max(0, i - 1)], b = p[i], c = p[i + 1], d = p[std::min(i + 2, (int)p.size() - 1)];
        int n = (int)ceilf(len(c - b) / 2.f);
        for (int j = 0; j < n; j++) {
          float t = float(j) / n;
          w.p.push_back(b + ((c - a) + ((a*2 - b*5 + c*4 - d) + (b*3 - a - c*3 + d)*t)*t)*(.5f*t));
        }
      }
      w.p.push_back(p.back());
      out.push_back(std::move(w));
    };
    curve(8.4f, true, {{440,-1905}, {440,-1945}, {472,-1980}, {526,-2018}, {562,-2100}, {600,-2130},
                       {635,-2188}, {682,-2215}, {737,-2198}, {767,-2140}, {759,-2060}, {814,-1980}, {792,-1935}, {792,-1905}});
    curve(4, false, {{682,-2215}, {765,-2242}, {848,-2272}, {TIP_X,-2287}, {TIP_X,-2295}});
    curve(3.6f, false, {{TIP_X,-2287}, {972,-2282}, {1030,-2280}, {1075,-2280}});
    curve(3.6f, false, {{562,-2100}, {540,-2118}, {510,-2120}, {475,-2125}, {448,-2120}});
    curve(4, false, {{616,-1910}, {643,-1970}, {608,-2042}, {630,-2110}, {682,-2215}});
    for (bool east : {false,true}) {
      KitWay walk{4.6f, false, {}};
      for (float z = stZ(ST_FULL); z >= -2310; z -= 2) {
        float inset = 8 + 9*smooth(-1380,-1610,z);
        walk.p.push_back({east ? eastShoreX(z) - inset : westShoreX(z) + inset, z});
      }
      out.push_back(std::move(walk));
    }
    float wl = westShoreX(-2310) + 17, er = eastShoreX(-2310) - 17;
    curve(3.8f, false, {{wl,-2310}, {lerp(wl, TIP_X, .45f),-2328}, {TIP_X,-2338}, {lerp(TIP_X, er, .55f),-2328}, {er,-2310}});
    for (int n : {67,69,71}) {
      float z = stZ(n);
      int k = streetInset(n);
      curve(4, false, {{avX(k)-10,z}, {westShoreX(z)+17,z}});
      curve(4, false, {{avX(AV_N-1-k)+10,z}, {eastShoreX(z)-17,z}});
    }
    // Battery Park. A low waterfront drive frames a broad common, with a
    // continuous promenade and a fork around the mariners' monument.
    curve(8.4f, true, {{440,1753}, {440,1800}, {382,1878}, {410,1948}, {504,1980}, {590,1990},
                       {714,1977}, {806,1936}, {846,1866}, {792,1798}, {792,1753}});
    for (bool east : {false,true}) {
      KitWay walk{4.6f, false, {}};
      for (float z = stZ(ST_SOUTH); z <= 2080; z += 2)
        walk.p.push_back({east ? eastShoreX(z) - 13 : westShoreX(z) + 13, z});
      out.push_back(std::move(walk));
    }
    curve(4.6f, false, {{westShoreX(2080)+13,2080}, {524,2102}, {SOUTH_X,2108}, {670,2102}, {eastShoreX(2080)-13,2080}});
    for (int n : {31,29,27,25}) {
      float z = stZ(n);
      int k = streetInset(n);
      curve(4, false, {{avX(k)-10,z}, {westShoreX(z)+13,z}});
      curve(4, false, {{avX(AV_N-1-k)+10,z}, {eastShoreX(z)-13,z}});
    }
    curve(4, false, {{382,1878}, {312,1850}, {westShoreX(1840)+13,1840}});
    curve(4, false, {{846,1866}, {960,1905}, {eastShoreX(1920)-13,1920}});
    curve(5, false, {{616,1756}, {637,1840}, {590,1930}, {590,1990}});
    for (float side : {-1.f,1.f})
      curve(4, false, {{590,1990}, {590+side*7,2032}, {590+side*10,2056}, {590+side*6,2082}, {590,2108}});
    return out;
  }();
  return ways;
}
