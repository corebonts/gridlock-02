#pragma once
// Where the time of a picture goes. Only in a benchmark build (GRIDLOCK_PROFILE, `build.sh --bench`); in every other build these are nothing.
//
//   { PROFILE("life"); life.step(...); }        // main thread: from here to the end of the block
//   PROFILE_NEXT("police");                     // ends the last one of this block and starts another
//   GPU_PASS("bloom");                          // what is sent to the GPU from here to the next GPU_PASS or the end of the picture
//
// Name a part of something "whole.part". Something that is called many times in a picture is added up. Give a new pass or system its name here and
// tools/benchmark.py lists it by itself. Keep scopes coarse: each costs some 50 ns.
//
// The GPU can only time one thing at once, so every second picture times the whole and those between take the passes in turn. On a GPU that
// works in tiles the time of one pass is a good guess and no more: confirm a big one by leaving the pass out.
#ifdef GRIDLOCK_PROFILE
#include <algorithm>
#include <chrono>
#include <cstring>
#include <deque>
#include <string>
#include <vector>

// Main thread only.
namespace Profile {
inline double now() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

// ---- numbers, one per picture ----
struct Slot {
  const char *kind, *name;  // kind: cpu, gpu (both milliseconds) or count
  double sum = 0;           // of the picture in hand
  std::vector<float> seen;
};
inline std::deque<Slot> slots;  // a deque: references stay good
inline bool on = false;         // pictures are being recorded
inline Slot &slot(const char *kind, const char *name) {
  for (auto &q : slots)
    if (!strcmp(q.name, name) && !strcmp(q.kind, kind)) return q;
  slots.push_back({kind, name, 0, {}});
  return slots.back();
}

struct Timer {
  Slot *s;
  double t;
  explicit Timer(Slot &q) : s(&q), t(now()) {}
  Timer(const Timer &) = delete;
  ~Timer() { s->sum += now() - t; }
  void next(Slot &q) {
    const double n = now();
    s->sum += n - t;
    s = &q;
    t = n;
  }
};

// ---- the GPU ----
struct Gpu {
  static const int RING = 16;  // pictures until an answer must have come
  struct Ask {
    GLuint q = 0;
    Slot *s = nullptr;  // null: free
  } ring[RING];
  std::vector<Slot *> pass;  // every pass met so far, in order
  Slot *want = nullptr;      // what this picture times
  bool open = false;
  int at = 0, turn = 0, late = 0;

  void collect(bool wait) {
    for (auto &a : ring) {
      if (!a.s) continue;
      GLint ok = 0;
      if (!wait) glGetQueryObjectiv(a.q, GL_QUERY_RESULT_AVAILABLE, &ok);
      if (!ok && !wait) continue;
      GLuint64 ns = 0;
      glGetQueryObjectui64v(a.q, GL_QUERY_RESULT, &ns);
      const float ms = ns * 1e-6f;
      if (on && ms < 2000) a.s->seen.push_back(ms);
      a.s = nullptr;
    }
  }
  void start() {
    if (open) return;
    Ask &a = ring[at];
    if (a.s) {  // no answer yet: this one goes unasked
      late++;
      return;
    }
    if (!a.q) glGenQueries(1, &a.q);
    glBeginQuery(GL_TIME_ELAPSED, a.q);
    a.s = want;
    open = true;
  }
  void stop() {
    if (!open) return;
    glEndQuery(GL_TIME_ELAPSED);
    open = false;
    at = (at + 1) % RING;
  }
  void begin() {
    want = nullptr;
    if (!gGlesCaps.hasTimerQuery) return;
    collect(false);
    turn++;
    if (turn & 1 || pass.empty()) {
      want = &slot("gpu", "whole");
      start();
    } else
      want = pass[(size_t)(turn / 2) % pass.size()];
  }
  void next(const char *name) {
    Slot &s = slot("gpu", name);
    if (std::find(pass.begin(), pass.end(), &s) == pass.end()) pass.push_back(&s);
    if (!want || !strcmp(want->name, "whole")) return;
    if (&s == want)
      start();
    else
      stop();
  }
};
inline Gpu gpu;

// ---- one picture, one recording ----
inline void frameBegin() {
  for (auto &q : slots) q.sum = 0;
  gpu.begin();
}
inline void frameEnd() {
  gpu.stop();
  if (!on) return;
  for (auto &q : slots)
    if (strcmp(q.kind, "gpu")) q.seen.push_back((float)q.sum);
}
inline void record() {
  gpu.collect(true);
  gpu.late = 0;
  for (auto &q : slots) q.seen.clear();
  on = true;
}
// Ends the recording: one line for each number, "scene kind name median 95th-percentile mean samples", with tabs between.
inline std::string report(const char *scene) {
  gpu.collect(true);
  on = false;
  std::string out;
  for (auto &q : slots) {
    std::vector<float> v = q.seen;
    if (v.empty()) continue;
    std::sort(v.begin(), v.end());
    double sum = 0;
    for (float x : v) sum += x;
    char line[256];
    snprintf(line, sizeof line, "%s\t%s\t%s\t%.4f\t%.4f\t%.4f\t%zu\n", scene, q.kind, q.name, v[v.size() / 2], v[v.size() * 95 / 100], sum / v.size(), v.size());
    out += line;
  }
  if (gpu.late) out += std::string(scene) + "\tcount\tgpu answers missed\t" + std::to_string(gpu.late) + "\t0\t0\t1\n";
  return out;
}
}  // namespace Profile

#define PROFILE_SLOT(kind, name)                         \
  ([]() -> Profile::Slot & {                             \
    static Profile::Slot &q = Profile::slot(kind, name); \
    return q;                                            \
  }())
#define PROFILE(name) Profile::Timer profile_(PROFILE_SLOT("cpu", name))
#define PROFILE_NEXT(name) profile_.next(PROFILE_SLOT("cpu", name))
#define PROFILE_COUNT(name, n) (PROFILE_SLOT("count", name).sum += (double)(n))
#define GPU_PASS(name) Profile::gpu.next(name)
#else
#define PROFILE(name) ((void)0)
#define PROFILE_NEXT(name) ((void)0)
#define PROFILE_COUNT(name, n) ((void)0)
#define GPU_PASS(name) ((void)0)
#endif
