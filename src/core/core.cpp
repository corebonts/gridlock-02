#define GRIDLOCK_CORE_IMPL
#include "core/core.h"

GlesCaps gGlesCaps;
FontBank gFontBank;
std::string gAndroidSaveDir;

Rng gRng(77);
bool gGamepadActive = false;
float gTouchOsdAlpha = 0.f;
std::function<void(float)> gDrawTouchOsd;
float gTime = 0;

Env gEnv;
Renderer R;
Atlas gAtlas;
UI ui;
RoadMap gMap;

const std::vector<vec3> NJ_TRACK = [] {
  std::vector<vec3> o;
  for (vec2 g : njCourse().gate) {
    float y = 0, d = 1e9f;
    for (auto &q : njCourse().p) {
      float e = len(vec2{q.x, q.z} - g);
      if (e < d) {
        d = e;
        y = q.y;
      }
    }
    o.push_back({g.x, PIT_Y + .1f + y, g.y});
  }
  return o;
}();

#ifdef GRIDLOCK_GEOMETRY_AUDIT
#include <map>
std::vector<Mesh> geometryUploads;
// Interns the chain of return addresses that led to a vertex. Needs -fno-omit-frame-pointer.
namespace {
constexpr int WHO_DEPTH = 7;
using WhoChain = std::array<uintptr_t, WHO_DEPTH>;
std::mutex whoLock;
std::map<WhoChain, uint32_t> whoIds;  // numbered as they come: a hash for a name would now and then blame the wrong line
std::vector<WhoChain> whoTable;       // chain of number i + 1
}
uint32_t geometryWho() {
  WhoChain c{};
  void **fp = (void **)__builtin_frame_address(0);
  for (int i = 0; i < WHO_DEPTH && fp; i++) {
    c[i] = (uintptr_t)fp[1];
    void **up = (void **)fp[0];
    if (up <= fp || (char *)up - (char *)fp > 1 << 20) break;
    fp = up;
  }
  static thread_local std::map<WhoChain, uint32_t> seen;
  uint32_t &id = seen[c];
  if (!id) {
    std::lock_guard<std::mutex> g(whoLock);
    uint32_t &known = whoIds[c];
    if (!known) {
      whoTable.push_back(c);
      known = (uint32_t)whoTable.size();
    }
    id = known;
  }
  return id;
}
// Offsets into the executable, innermost first, comma separated: what addr2line takes.
std::string geometryWhoText(uint32_t id) {
  WhoChain c{};
  {
    std::lock_guard<std::mutex> g(whoLock);
    if (!id || id > whoTable.size()) return "";
    c = whoTable[id - 1];
  }
  Dl_info self{};
  dladdr((const void *)&geometryWho, &self);
  std::string o;
  for (uintptr_t a : c) {
    if (a <= (uintptr_t)self.dli_fbase) continue;
    char b[24];
    snprintf(b, sizeof b, "%s%llx", o.empty() ? "" : ",", (unsigned long long)(a - (uintptr_t)self.dli_fbase - 1));
    o += b;
  }
  return o;
}
#endif
