#pragma once
// Live tuning. TUNE("camera.car.dist", 3.0f) is the plain number 3.0f in a release build. A dev build (GRIDLOCK_TUNE)
// takes it from tune.txt in the save folder when the file names it, and looks at the file again while the game runs:
//
//   camera.car.dist 3.6        # one "name value" on a line
//   vehicle.yellow_cab.grip 1.1
//   touch.a.x -20
//
// tune_keys.txt, written next to it, lists the names known so far with their values in the code.
// The value that turns out right has to be put into the code: players never get the file.
#ifdef GRIDLOCK_TUNE
#include <sys/stat.h>

#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>

// Main thread only.
namespace Tuning {
struct Value {
  float *at, def;
};
inline std::map<std::string, Value> known;
inline std::map<std::string, float> wanted;
inline std::string dir;
inline struct timespec seen {};
inline off_t size = -1;
inline bool list = false;  // names have come up that are not in tune_keys.txt yet

inline void add(const std::string &name, float *at) {
  known[name] = {at, *at};
  const auto w = wanted.find(name);
  if (w != wanted.end()) *at = w->second;
  list = true;
}
struct Number {
  float v;
  Number(const char *name, float def) : v(def) { add(name, &v); }
};
inline void parse(const char *line) {
  char name[96];
  float v;
  if (sscanf(line, " %95[^ #\t\r\n] %f", name, &v) == 2 && v > -1e6f && v < 1e6f) wanted[name] = v;
}
// True when the file has changed: everything has its new value then. A line that is gone takes the value in the code again.
inline bool poll() {
  if (dir.empty()) return false;
  if (list) {
    list = false;
    if (FILE *f = fopen((dir + "/tune_keys.txt").c_str(), "w")) {
      for (auto &q : known) fprintf(f, "%s %g\n", q.first.c_str(), q.second.def);
      fclose(f);
    }
  }
  struct stat st;
  const std::string path = dir + "/tune.txt";
  const bool there = !stat(path.c_str(), &st);
  if (!there) st = {};
  if (there ? st.st_mtim.tv_sec == seen.tv_sec && st.st_mtim.tv_nsec == seen.tv_nsec && st.st_size == size : size < 0) return false;
  seen = st.st_mtim;
  size = there ? st.st_size : -1;
  wanted.clear();
  if (FILE *f = there ? fopen(path.c_str(), "r") : nullptr) {
    char line[256];
    while (fgets(line, sizeof line, f)) parse(line);
    fclose(f);
  }
  for (auto &q : known) {
    const auto w = wanted.find(q.first);
    *q.second.at = w != wanted.end() ? w->second : q.second.def;
  }
  return true;
}
}  // namespace Tuning
#define TUNE(name, def)                       \
  ([]() -> float {                            \
    static const Tuning::Number q(name, def); \
    return q.v;                               \
  }())
#else
#define TUNE(name, def) (def)
#endif
