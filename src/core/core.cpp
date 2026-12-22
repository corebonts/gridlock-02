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
