// Live tuning (src/core/tune.h): a value from tune.txt arrives while the game runs, and the value in the code is back when the line or the file is gone.
// Run with ./tools/run_game_test.sh tools/test_tune.cpp --dev
#include "src/gridlock.cpp"
#include <cassert>

#ifdef GRIDLOCK_TUNE
static void put(const std::string &dir, const char *text) {
  FILE *f = fopen((dir + "/tune.txt").c_str(), "w");
  assert(f);
  fputs(text, f);
  fclose(f);
}
static float dist() { return TUNE("test.dist", 3.5f); }

int main() {
  char name[] = "/tmp/gridlock-tune-XXXXXX";
  assert(mkdtemp(name));
  const std::string dir = name;
  gAndroidSaveDir = dir;
  const float grip = VEH[VK_CAB].grip, other = VEH[VK_BUS].grip;
  assert(dist() == 3.5f);
  game.tune(1);
  assert(dist() == 3.5f && VEH[VK_CAB].grip == grip);

  put(dir, "# a comment\ntest.dist 4.25   # farther\nvehicle.yellow_cab.grip 1.5\nno.such.name 7\nvehicle.bus.grip\n");
  game.tune(1);
  assert(dist() == 4.25f && VEH[VK_CAB].grip == 1.5f && VEH[VK_BUS].grip == other);
  assert(TUNE("no.such.name", 1.f) == 7);  // a value that is first asked for after the file was read

  put(dir, "test.dist 5\n");
  game.tune(1);
  assert(dist() == 5 && VEH[VK_CAB].grip == grip);
  remove((dir + "/tune.txt").c_str());
  game.tune(1);
  assert(dist() == 3.5f);
  assert(!access((dir + "/tune_keys.txt").c_str(), R_OK));
  remove((dir + "/tune_keys.txt").c_str());
  rmdir(dir.c_str());
  puts("Tuning passed");
  return 0;
}
#else
int main() {
  puts("Tuning is only in a dev build");
  return 0;
}
#endif
