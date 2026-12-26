#pragma once
#include "world/world_types.h"

struct KitData {
  Mesh mesh, glass;
  std::vector<Solid> sol;
  std::vector<Rail> rails;
  std::vector<Emitter> emit;
  std::vector<Light> lights;
  std::vector<Prop> props;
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

  void blockNear(const Block &b, const LotCollapseMask *mask = nullptr);
  void blockFar(const Block &b, const LotCollapseMask *mask = nullptr);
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
  static bool buildCollapseLot(const Block &b, int lotIdx, int startTier, int endTier, std::vector<CollapseChunkBuild> &outChunks, vec3 &outFootCenter,
                               float &outHeight, float &outRadius, uint32_t &outWallCol, bool &outIsCurtain);
};
