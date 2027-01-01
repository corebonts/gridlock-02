#pragma once
#include "world/world_types.h"

// Only damage rebuilds need to remember which triangles belong to a lot
// and which form a single fixture. Each worker records its own build.
namespace Fracture {
struct Ranges {
  struct Lot {
    int key;
    size_t first, last, glassFirst, glassLast;
  };
  struct Mount {
    vec3 anchor, normal;
    size_t first, last;
    // Clip projecting trim, awnings and signs at the wall they hang on.
    vec3 project(vec3 p) const { return p - normal * std::max(0.f, dot(p - anchor, normal)); }
  };
  std::vector<Lot> lots;
  std::vector<Mount> fixtures, walls;
  inline static thread_local Ranges *current = nullptr;
  Ranges *previous = current;
  explicit Ranges(bool record) { current = record ? this : nullptr; }
  ~Ranges() { current = previous; }
};
struct Fixture {
  const Mesh &mesh;
  Ranges::Mount mount;
  Fixture(const Mesh &m, vec3 p, vec3 wallNormal = {}) : mesh(m), mount{p, wallNormal, m.i.size(), 0} {}
  ~Fixture() {
    if (!Ranges::current || mesh.i.size() == mount.first) return;
    mount.last = mesh.i.size();
    auto &list = dot(mount.normal, mount.normal) > 0 ? Ranges::current->walls : Ranges::current->fixtures;
    list.push_back(mount);
  }
};
} // namespace Fracture

struct KitData {
  Mesh mesh, glass;
  std::vector<Solid> sol;
  std::vector<Rail> rails;
  std::vector<Emitter> emit;
  std::vector<Light> lights;
  std::vector<Prop> props;
  std::vector<Fitting> fits;
  vec3 fountain{-17, 0, 18.5f};
  float fountainR = 3.7f, fountainY = .42f;
};

struct Kit : KitData {
  using Spot = KitSpot;
  using Item = KitItem;
  using Cut = KitCut;
  using Use = KitUse;
  using Face = KitFace;
  using Tier = KitTier;
  using Lot = KitLot;
  using SignalHead = KitSignalHead;
  using Street = KitStreet;

  struct East {
    using Way = KitWay;
    static const std::vector<Way> &ways();
  };

  static vec4 tBoard;
  static constexpr float CAB_E = -463, CAB_W = -1352, TOWER_TOP = 116, CAB_GAP = .78f, CAB_R = .40f;

  MB mb() { return MB(&mesh); }

  int solid(SolidType t, vec3 c, vec3 h, float yaw, float y0, float ya, float yb, int surf, bool thin = false);
  void edges();
  void settle();
  void protoProp(int kind);

  void paintProps();
  void paintShops();
  void paintCity();
  void paintWest();
  void paintEast();
  void paintJersey();
  void paintExt();
  void vignette(const ExtVignetteDesc &v, bool fine);

  void blockNear(const Block &b);
  void blockFar(const Block &b);
  void shoreNear(int a);
  void shoreFar(int a);
  void eastNear(int a);
  void eastFar(int a);
  void parkNear(float x0, float x1, float z0, float z1);
  void parkFar(float x0, float x1, float z0, float z1);
  void edgeNear(bool north, int a, float x0, float x1, float z0, float z1);
  void edgeFar(bool north, int a, float x0, float x1, float z0, float z1);
  void bridgeNear(float x0, float x1);
  void bridgeFar(float x0, float x1);
  void tunnelNear(float x0, float x1);
  void tunnelFar(float x0, float x1);
  void tunnelSkateNear();
  void tunnelSkateFar();
  void metroNear(int line, float s0, float s1);
  void metroFar(int line, float s0, float s1);
  void metroHead(int way);
  void airfield(int i, bool fine);
  void jerseyNear(float x0, float x1, float z0, float z1);
  void jerseyFar(float x0, float x1, float z0, float z1);
  void waterFar();
  void puddles();

  void tourBoat(vec3 p, float yaw, float L, float B, int decks, unsigned hullC, unsigned band_, int name, bool fine);
  void sailBoat(vec3 p, float yaw, float L, int seed, bool fine);
  void smallBoat(vec3 p, float yaw, int kind, int seed, bool fine);

  static void hull(MB &m, float L, float B, float yd, float rake, Finish paint, unsigned boot, int n, float full = .66f, float sheer = 0, float stern = .8f);
  static void deckTop(MB &m, float L, float B, float y, float full, float stern, float sheer, int n);
  static float cableY(float x);
  static float cableZ(float x);
  static int parkSurf(float x, float z);
  static std::vector<Lot> plan(const Block &b);
  static Street furnish(const Block &b, const std::vector<Lot> &lots);
  static void kerbSpots(const Block &b, std::vector<Spot> &out);
  static void extraSpots(std::vector<Spot> &out);
  static void signalHeads(int node, std::vector<SignalHead> &out);
  static void westLive(MB &b, vec3 eye);
};
