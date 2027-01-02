// Everything the save file knows has to come back out of the running game: SaveData::each is walked with values that
// differ from the defaults, the game takes them over (apply, options), hands them back (take), and every line must match.
// A new field that is missing from take() or apply() fails here by its key, without anything being added to this test.
// Run with ./tools/run_game_test.sh tools/test_saves.cpp --dev
#include "src/gridlock.cpp"
#define main gridlock_host_main
#include "linux/linux_main.cpp"
#undef main
#include <cassert>
#include <map>

static int bad = 0;
#define CHECK(x) \
  do {           \
    if (!(x)) printf("FAIL line %d: %s\n", __LINE__, #x), bad++; \
  } while (0)

// Puts something into every field. Full: whole sets and the upper end of small ranges; otherwise every third of a set
// and other numbers, so that places which have been swapped show as well.
struct Fill {
  bool full;
  int n = 0;
  void set(const char *k, uint64_t &v, int count) {
    v = 0;
    for (int i = 0; i < count; i++)
      if (full || (i + n) % 3 == 0) v |= 1ull << i;
    n++;
    if (!strcmp(k, "wanted")) {  // only what can be asked for is kept
      uint64_t can = 0;
      for (auto &q : LIST) can |= 1ull << q.kind;
      v &= can;
    }
  }
  template <class T>
  void num(const char *, T &v, double lo, double hi) {
    n++;
    const double span = hi - lo;
    if (span <= 10) {
      const T a = (T)(full ? hi : lo), b = (T)(full ? lo : hi);
      v = v == a ? b : a;
      return;
    }
    // Small enough for a float to hold exactly.
    double q = lo + fmod(n * 37 + (full ? 11 : 5), std::min(span, 4000.));
    if (T(.5) != T(0) && q + .5 <= hi) q += .5;
    v = (T)q;
  }
  template <class T>
  void row(const char *k, T *v, int count, double lo, double hi) {
    for (int i = 0; i < count; i++) num(k, v[i], lo, hi);
  }
  void cars(const char *, std::vector<std::pair<int, unsigned>> &v) {
    v.clear();
    for (int i = 0; i < (full ? 32 : 5); i++) v.push_back({i % 6, 0x102030u * (unsigned)(i % 7 + 1)});
  }
  void names(const char *, std::vector<std::string> &v) { v = {"Pier rail", "The long ledge"}; }
};

static std::map<std::string, std::string> lines(const SaveData &d) {
  std::map<std::string, std::string> m;
  const std::string s = Saves::text(d);
  for (size_t i = 0; i < s.size();) {
    const size_t e = s.find('\n', i), b = s.find(' ', i);
    if (b < e) m[s.substr(i, b - i)] += s.substr(b, e - b);
    i = e + 1;
  }
  return m;
}
static void same(const char *what, const SaveData &want, const SaveData &got) {
  const auto a = lines(want), b = lines(got);
  CHECK(a.size() == b.size());
  for (auto &q : a) {
    const auto it = b.find(q.first);
    if (it == b.end() || it->second != q.second) {
      printf("FAIL %s: '%s' went in as%s and came out as%s\n", what, q.first.c_str(), q.second.c_str(),
             it == b.end() ? " nothing" : it->second.c_str());
      bad++;
    }
  }
}
static void through(const char *what, SaveData d) {
  d.mend();
  SaveData read;
  CHECK(Saves::parse(Saves::text(d), read));
  same((std::string(what) + ", file").c_str(), d, read);
  saves.held = d;
  saves.options();
  saves.apply(d);
  same((std::string(what) + ", game").c_str(), d, saves.take());
}

// A file as the first version wrote it, with the keys there were then. This text never changes.
static const char *FIRST =
    "GRIDLOCK 02 SAVE 1\n# comment\njobs 0 1 2 3\ncash 4321\nseconds 5400\nrides 3 0xd8201a 10 0x101214\nride 1\nmurray 2\n"
    "vesper_gone 0\nmurray_rang 1\nguns 0 2 4\nammo 0 0 60 0 3 0\nweapon 2\narmor 0.5\ntapes 1 3\nsecret_tape 1\njumps 0 7\nraces 1\n"
    "spots 0 2\nlap 88.5\nwanted 1 8\nhour 21.25\nscore 7000\ncombo 900\nearned 9000\nmeters 10 20 30 40\nair 2.5\ntop 41\nstolen 6\n"
    "crashes 7\nwrecks 8\nbusted 9\nwiped_out 10\nskated Pier rail\nlessons 0 5\ntold 1 2\ncoach 3 4 5\npinned 1\npin 100 -200\n"
    "music 0\nshake 0\ninvert 1\nmouse 3\nweather 1\nradio_off 1\nshow_fps 1\nfps_limit 4\ncamera 1 2\nno_such_key 5\nend\n";

static void first() {
  SaveData d;
  CHECK(Saves::parse(FIRST, d));
  CHECK(d.jobs == 0xf && d.cash == 4321 && d.secs == 5400 && d.bought == 2 && d.asked && !d.gone);
  CHECK(d.rides.size() == 2 && d.rides[0].first == VK_SPORT && d.rides[1].second == 0x101214 && d.pick == 1);
  CHECK(d.guns == 0x15 && d.ammo[WP_PISTOL] == 60 && d.ammo[WP_LAUNCHER] == 3 && d.weapon == WP_PISTOL && d.armor == .5f);
  CHECK(d.lostTapes.tapes == 0xa && d.lostTapes.secretTape && d.lostTapes.secretTapes == 1 && d.jumps == 0x81 && d.races == 2 && d.spots == 5);
  CHECK(d.lap == 88.5f && d.hour == 21.25f && d.score == 7000 && d.combo == 900 && d.way[3] == 40);
  CHECK(!d.music && !d.shake && d.invert && d.mute && d.showFps && d.fpsLimit == 4 && d.gain == 3 && d.view[1] == 2);
  CHECK(!d.homes.deeds && !d.homes.lastHome && !d.freeroam.boardsMask && !d.flights.done && !d.flights.gold && d.compass3d && d.fsrMode == 1 && !d.lowEffects);  // what came later has its default
  through("first version", d);
}

// A new game forgets what the features keep, and a change of it is noticed, but not what has only been seen.
static void features() {
  SaveData d;
  Fill f{true};
  d.each(f);
  d.mend();
  Features::apply(d);
  const uint64_t full = Features::mark();
  lostTapes.tapes ^= 2;
  CHECK(Features::mark() != full);
  lostTapes.tapes ^= 2;
  freeroam.speedBest[3] += 1;
  CHECK(Features::mark() != full);
  freeroam.speedBest[3] -= 1;
  freeroam.seenBoards ^= 4;
  CHECK(Features::mark() == full);
  saves.anew();
  CHECK(Features::mark() != full && !freeroam.boardsSmashed && !homes.deeds);
  SaveData now, none;
  Features::take(now);
  same("new game, features", none, now);
}

int main() {
  gStory = false;
  gLinuxNoAudio = true;
  linux_host::initLinuxFonts("");
  linux_host::HeadlessEgl egl;
  const bool ok = egl.init(640, 360);
  assert(ok);
  gGlesCaps.init();
  game.init();
  game.mode = Game::PLAY;
  front.title = false;

  first();
  for (bool full : {true, false}) {
    SaveData d;
    Fill f{full};
    d.each(f);
    d.gone = false;  // it stands for the first car of his own: with cars in the garage it says nothing
    for (size_t i = d.rides.size(); i < 32; i++) d.rideMods[i] = 0;  // no car, no parts
    through(full ? "full" : "sparse", d);
  }
  SaveData gone;
  gone.jobs = 1;
  gone.gone = true;
  through("barricade", gone);
  through("empty", SaveData());
  features();

  W.shut();
  egl.shutdown();
  printf(bad ? "SAVES FAILED: %d\n" : "SAVES PASSED\n", bad);
  return bad != 0;
}
