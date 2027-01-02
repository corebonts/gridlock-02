#include "entities/outfit_art.inl"
// ---- the loaded city ---------------------------------------------------------
static void paintBikes();
extern void paintExtCarSigns();
void paintPlaces();
void paintTrains();
enum TileKind { TK_BLOCK, TK_SHORE, TK_EAST, TK_PARK, TK_EDGE_N, TK_EDGE_S, TK_BRIDGE, TK_JERSEY, TK_AIRFIELD, TK_WATER, TK_TUNNEL, TK_METRO };
struct Tile {
  enum State { EMPTY, QUEUED, BUILT, LIVE };
  int id = 0;
  TileKind kind = TK_BLOCK;
  int a = 0, b = 0;
  float x0 = 0, x1 = 0, z0 = 0, z1 = 0;
  float s0 = 0, s1 = 0;  // a TK_METRO tile: from where to where along line a
  std::atomic<int> state{EMPTY};  // a, b: which block, street or cell of its kind
  GpuMesh mesh, glass, far;
  Kit *kit = nullptr;
  Cooked cm, cg;
  int sol0 = 0, nsol = 0, rail0 = 0, nrail = 0, prop0 = 0, nprop = 0;
  std::vector<Emitter> emit;
  std::vector<Light> lights;
  std::vector<Fitting> fits;                   // what can be broken in it
  std::vector<std::pair<vec3, float>> wrecks;  // where something was broken, and when. Kept while the tile is away for a short time
  vec4 fountain{0, 0, 0, 0};
  float d = 0, swap = -9;
  bool going = false;  // swap: when its near and far looks last changed places; going: on the way back to the far one
  bool pinned = false; // held live up to DROP_R_DAMAGED while active destruction/broken rooftop props remain in view
  DamageSnapshot damage;
  int requested = 0, applied = 0, prepared = 0;
  float dist(vec3 p) const {
    // The eastern Jersey cells also build the export yard & south port refinery wharf beyond their terrain grid.
    const float east = kind == TK_JERSEY && a == 3 && z0 < OIL_Z1 && z1 > YARD_Z0 ? YARD_X : x1;
    float dx = std::max({x0 - p.x, 0.f, p.x - east}), dz = std::max({z0 - p.z, 0.f, p.z - z1});
    return sqrtf(dx * dx + dz * dz);
  }
};
// Hands out runs of consecutive slots, so indices into the shared arrays stay valid while a tile is loaded.
struct Slots {
  std::vector<std::pair<int, int>> gap;
  int top = 0;
  int take(int n);
  void give(int a, int n);
};

#include "fracture_geometry.inl"
#include "openings.inl"

struct World {
  static constexpr float GC = 8, PAD = 1.3f, NEAR_R = 150, METRO_TILE = 48, DROP_R = 230, DROP_R_DAMAGED = 420, SWAP = .7f;
  static const int GX = 512 + NJ_EXTENSION / 8, GZ = 345 + (NORTH_EXTENSION + SOUTH_EXTENSION) / 8;  // collision cells; NEAR_R: tiles closer than this are built in full, and dropped beyond DROP_R; SWAP: seconds in which
                                        // one look melts into the other
  std::vector<Solid> sol;
  std::vector<Rail> rails;
  std::vector<Prop> props;
  std::vector<Emitter> emit;
  Slots sSol, sRail, sProp;
  std::vector<std::vector<int>> cell, rcell;
  mutable std::vector<uint32_t> mark, rmark;  // the last query that saw a solid or rail
  mutable uint32_t stamp = 0;
  std::vector<std::unique_ptr<Tile>> tile;
  vec3 fountain{-17, 0, 18.5f};
  float fountainR = 3.7f, fountainY = .42f;
  int version = 0;
  GpuMesh propMesh[PR_COUNT], propGlass[PR_COUNT];
  Kit proto[PR_COUNT];
  int live = 0;  // version changes whenever the loaded set does

  // ---- queries. Indices into sol, rails and props stay valid while their tile is loaded ----
  static int cx(float x) { return std::max(0, std::min(GX - 1, (int)floorf((x + 2060 + NJ_EXTENSION) / GC))); }
  static int cz(float z) { return std::max(0, std::min(GZ - 1, (int)floorf((z + 1520 + NORTH_EXTENSION) / GC))); }
  // Calls fn(index, solid) for every solid whose footprint may come within r of (x, z); fn returns true to stop.
  template <class F>
  void near(float x, float z, float r, F &&fn) const {
    if (r <= PAD) {
      for (int i : cell[cz(z) * GX + cx(x)])
        if (fn(i, sol[i])) return;
      return;
    }
    const uint32_t now = ++stamp;  // fn may ask the world something itself, which moves the stamp on
    int a0 = cx(x - r), a1 = cx(x + r), b0 = cz(z - r), b1 = cz(z + r);
    for (int b = b0; b <= b1; b++)
      for (int a = a0; a <= a1; a++)
        for (int i : cell[b * GX + a])
          if (mark[i] != now) {
            mark[i] = now;
            if (fn(i, sol[i])) return;
          }
  }
  template <class F>
  void railsNear(float x, float z, float r, F &&fn) const {  // fn(index, rail)
    const uint32_t now = ++stamp;
    int a0 = cx(x - r), a1 = cx(x + r), b0 = cz(z - r), b1 = cz(z + r);
    for (int b = b0; b <= b1; b++)
      for (int a = a0; a <= a1; a++)
        for (int i : rcell[b * GX + a])
          if (rmark[i] != now) {
            rmark[i] = now;
            fn(i, rails[i]);
          }
  }
  std::vector<int> list(vec3 p, float r) const;
  std::vector<int> railList(vec3 p, float r) const;
  Ground ground(float x, float z, float yMax) const;
  bool cone(const Solid &s) const {
    return s.prop >= 0 && props[s.prop].kind == PR_CONE;
  }  // only cars feel traffic cones; whoever walks or rolls into one kicks it over
  bool collide(vec3 &p, float r, float step, float height, vec3 &nOut, int ignore = -1, int *who = nullptr) const;
  mutable bool noTrains = false;  // rays go through the cars of the metro meanwhile: what a bullet does to them Metro::path knows
  float ray(vec3 o, vec3 d, float maxT, bool all = false,
            int *who = nullptr) const;
  float sight(vec3 o, vec3 d, float maxT, bool all = false) const;
  bool clear(vec3 a, vec3 b) const;

  void breakProp(int i);
  void breakFit(Tile &t, Fitting &f, float at);  // takes it out of the world; whoever broke it makes the noise and the pieces
  void mendFits();                               // all of them stand again
  static void showFit(Tile &t, Fitting &f, bool wreck);
  static void place(const Kit &k, const Prop &q, std::vector<Solid> &so, std::vector<Rail> &ra,
                    std::vector<Emitter> *em);

  void addTile(TileKind k, int a, int b, float x0, float x1, float z0, float z1);
  void listTiles();
  static void buildNear(const Tile &t, Kit &k);
  static void buildFar(const Tile &t, Kit &k, const DamageSnapshot *mask = nullptr);
  Kit *assemble(const Tile &t, const DamageSnapshot *mask = nullptr, int after = 0, std::vector<Fracture::Skin> *skins = nullptr) const;
  void prepare(Tile &t, const DamageSnapshot *mask = nullptr) const;
  void commit(Tile &t);
  template <class F>
  static void eachCellOf(const Rail &r, std::vector<std::vector<int>> &g, F &&f) {
    int last = -1;
    for (float s = 0;; s += GC * .45f) {
      vec3 p = r.at(std::min(s, r.total));
      int c = cz(p.z) * GX + cx(p.x);
      if (c != last) f(g[c]);
      last = c;
      if (s >= r.total) break;
    }
  }
  template <class F>
  void eachCell(const Rail &r, F &&f) {
    eachCellOf(r, rcell, f);
  }
  template <class F>
  void eachCell(const Solid &s, F &&f) {  // all cells that it reaches, with PAD around it
    const vec2 r = s.reach();
    const int a0 = cx(s.cx - r.x - PAD), a1 = cx(s.cx + r.x + PAD), b0 = cz(s.cz - r.y - PAD), b1 = cz(s.cz + r.y + PAD);
    for (int b = b0; b <= b1; b++)
      for (int a = a0; a <= a1; a++) f(cell[b * GX + a]);
  }
  void link(int id, const Solid &s);
  void unlink(int id);
  void settle(Tile &t, const Kit &k);
  void vacate(Tile &t);
  void drop(Tile &t);
  int addDynSolid(const Solid &s);
  void updateDynSolid(int id, const Solid &s);
  void relist();

  // ---- async collapse & far-skyline rebuilds ----
  struct RebuildJob {
    int tileId, revision, after;
    DamageSnapshot mask;
  };
  struct RebuildResult {
    int tileId = -1, revision = 0;
    std::unique_ptr<Kit> kit;
    Cooked cm, cg, cf;
    std::vector<Fracture::Skin> skins;
  };
  std::deque<RebuildJob> rebuildJobs;
  std::deque<RebuildResult> rebuildDone;

  Tile *findBlockTile(int blockId);
  void enqueueRebuild(Tile &t, const DamageSnapshot &mask, int revision);
  bool popRebuild(RebuildResult &out);
  void processRebuildJob(const RebuildJob &job);
  void applyTileRebuild(RebuildResult &res);

  // ---- workers ----
  bool hold = false;
  std::vector<std::thread> pool;
  std::mutex mx;
  std::condition_variable cv;
  std::deque<Tile *> jobs;
  bool stop = false;
  int workers = 1;
  void run();
  void shut();
  ~World() { shut(); }  // whichever way the program ends
  template <class F>
  static void parallel(int n, F &&f) {
    int k = std::max(1, (int)std::thread::hardware_concurrency());
    std::atomic<int> at{0};
    std::vector<std::thread> v;
    for (int i = 0; i < k; i++)
      v.emplace_back([&] {
        for (int j; (j = at++) < n;) f(j);
      });
    for (auto &t : v) t.join();
  }
  template <class F>
  static void parallelPump(int n, F &&f, const std::function<void()> &pump) {
    if (!pump) {
      parallel(n, std::forward<F>(f));
      return;
    }
    int k = std::max(1, (int)std::thread::hardware_concurrency());
    std::atomic<int> at{0}, left{k};
    std::mutex m;
    std::condition_variable cvDone;
    std::vector<std::thread> v;
    for (int i = 0; i < k; i++)
      v.emplace_back([&] {
        for (int j; (j = at++) < n;) f(j);
        if (--left == 0) {
          std::lock_guard<std::mutex> lk(m);
          cvDone.notify_one();
        }
      });
    {
      std::unique_lock<std::mutex> lk(m);
      while (left.load() > 0) {
        cvDone.wait_for(lk, std::chrono::milliseconds(16));
        lk.unlock();
        pump();
        lk.lock();
      }
    }
    for (auto &t : v) t.join();
  }

  static void paintAtlasCpu();

  void initGeometry(const std::function<void(float)> &show, const std::function<void()> &pump = nullptr);

  void init(const std::function<void(float)> &show);
  // Keeps the right tiles loaded around p; v lets it look ahead. Call once per frame. With block set it finishes everything in range before returning.
  std::vector<vec3> projectileFocus;
  void stream(vec3 p, vec3 v, bool block = false, const std::function<void()> &pump = nullptr);
  void draw(vec3 eye, vec3 fwd);
};
SHARED World W;
// ---- what just happened ------------------------------------------------------
// Systems tell each other things through this list. Events raised during one tick can be read by everyone until the end of the next.
enum EvType {
  EV_CRASH,
  EV_PED_HIT,
  EV_PED_SCARED,
  EV_SHOT,
  EV_PUNCH,
  EV_JACK,
  EV_ENTER,
  EV_EXIT,
  EV_HORN,
  EV_PROP,
  EV_WRECKED,
  EV_EXPLODE,
  EV_TRICK,
  EV_BAIL,
  EV_WASTED,
  EV_BUSTED,
  EV_SPLASH,
  EV_NEARMISS,
  EV_AIR,
  EV_CASH,
  EV_COP_HIT,
  EV_COLLAPSE,
  EV_HELI_HIT
};
struct Event {
  int type;
  vec3 p;
  float mag;
  int who, by;
};  // who: vehicle, pedestrian or prop index; by: 0 the player, -1 nobody in particular, else a DriverKind. mag: closing speed, points, seconds or dollars as
    // fits the type
struct EventBus {
  std::vector<Event> now, last;
  void push(int t, vec3 p, float mag = 0, int who = -1, int by = -1) {
    if (now.size() < 256) now.push_back({t, p, mag, who, by});
  }
  void flip() {
    last.swap(now);
    now.clear();
  }
};  // read `last`
SHARED EventBus gEvents;

void lanternLights(vec3 eye);
