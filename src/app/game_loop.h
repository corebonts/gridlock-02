#include "../gameplay/airports.inl"
#include "../gameplay/marinas.inl"
// ============================================================================
//  24. GAME LOOP + WINDOW
// ============================================================================

struct Game {
  enum Mode { TITLE, PLAY, REPLAY, PAUSE } mode = TITLE;
  Input in;
  double acc = 0;
  Snap prev, cur, shown;
  View frozenView;
  float liveTime = 0;
  int variant = 0;
  Moment clip;
  float hour0 = 0, rain0 = 0, wet0 = 0, fog0 = 0;
  bool again = false;  // the weather to come back to; again: the same moment is shown once more
  bool profileInit = false;
  GLuint frozenFb = 0, frozenTex = 0;
  int frozenW = 0, frozenH = 0;
  float frozenHour = 0, frozenRain = 0, frozenWet = 0, frozenFog = 0;
  bool frozenShake = true;
  float frozenScale = 0;
  bool frozenLite = false;
  bool frozenValid = false;  // the paused menu reuses one world frame instead of redrawing the frozen street every frame
  bool mixedPaused = false;
  void init(const std::function<void(float)> &show = [](float) {});
  void warm(GLuint fb, int pw, int ph, float scale, const std::function<void(float)> &show = [](float) {});
  // A number that is none spreads to everything it touches. A car or a passer-by who has caught one is gone; the player is put back where he was well a moment
  // ago.
  static bool fine(vec3 p) { return fabsf(p.x) + fabsf(p.y) + fabsf(p.z) < 2e4f; }  // false for NaN as well
  void sane();
  void nobodys();
  void tick(bool control);
  void mix();
  float wantRep = 0;
  std::vector<Moment> clips;
  int clipIdx = 0;
  void streamClipFocus(const Moment &m);
  void startReplay(int clipDelta = 0, bool sameCut = false);
  void endReplay();
  void menu(float dt);
  View advance(float dt, bool fixed = false);
#ifdef GRIDLOCK_TUNE
  void tune(float dt);
#endif
  void frame(float dt, GLuint fb, int pw, int ph, float scale);
  void ensureFrozen(int w, int h);
  void renderWorld(const View &v, GLuint fb, int pw, int ph, float scale);
  void draw(const View &v, float dt, GLuint fb, int pw, int ph, float scale);
};
SHARED Game game;

// ---- what the window needs besides Cocoa, kept apart so that it can be tried without one ----
// Everything that can be held down: key codes 0-127, then shift, control and the two mouse buttons.
enum { SRC_SHIFT = 128, SRC_CTRL, SRC_LEFT, SRC_RIGHT, SRC_N };
static int mapKey(int code) {
  static const std::pair<int, int> k[] = {
      {13, K_UP},         {126, K_UP},        {1, K_DOWN},       {125, K_DOWN}, {0, K_LEFT},   {123, K_LEFT}, {2, K_RIGHT},  {124, K_RIGHT},
      {49, K_OLLIE},      {38, K_KICK},       {40, K_HEEL},      {37, K_SHOVE}, {32, K_TRE},   {34, K_HARD},  {31, K_IMP},   {45, K_INDY},
      {46, K_METHOD},     {6, K_REPLAY},      {8, K_CAM},        {15, K_RESET}, {11, K_MUSIC}, {35, K_PAUSE}, {53, K_PAUSE}, {48, K_HELP},
      {3, K_ENTER},       {5, K_BOARD},       {4, K_HORN},       {14, K_ACT},   {12, K_Q},     {7, K_X},      {9, K_V},      {17, K_T},
      {18, K_1},          {19, K_2},          {20, K_3},         {21, K_4},     {23, K_5},     {22, K_6}, {26, K_7},     {36, K_OK},    {76, K_OK},    {SRC_SHIFT, K_MANUAL},
      {SRC_CTRL, K_FIRE}, {SRC_LEFT, K_FIRE}, {SRC_RIGHT, K_AIM}};
  for (auto &q : k)
    if (q.first == code) return q.second;
  return -1;
}
struct Held {
  bool on[SRC_N] = {};
  // An action stays down as long as one of its sources is: letting go of the mouse does not stop the fire that CTRL holds.
  void set(int src, bool d, Input &in) {
    if (src < 0 || src >= SRC_N || on[src] == d) return;
    on[src] = d;
    const int k = mapKey(src);
    if (d) in.any = true;
    if (k < 0) return;
    bool any = false;
    for (int i = 0; i < SRC_N && !any; i++) any = on[i] && mapKey(i) == k;
    if (any && !in.down[k]) in.hit[k] = true;
    in.down[k] = any;
  }
  void none(Input &in) {
    memset(on, 0, sizeof on);
    memset(in.down, 0, sizeof in.down);
    memset(in.hit, 0, sizeof in.hit);
    in.mx = in.my = 0;
  }
};
// The time between two pictures as the game should see it, and how often to show one. The clock is read at odd moments, but pictures appear on the beat of the
// screen, so a step close to a whole number of beats becomes one; what was cut off is paid back little by little, so the game never runs fast or slow. A screen
// with more than 90 beats a second gets a picture on every beat only while the work fits with room to spare: an even 60 looks better than a 120 that stumbles.
struct Pacer {
  double hz = 60, last = 0, owe = 0, flip = 0, off = 0, due = 0;
  int each = 1, good = 0, bad = 0, rest = 0, slip = 0;
  bool loose = false;
  void screen(double h) {
    if (!(h >= 24 && h <= 500)) h = 60;
    if (fabs(h - hz) < .5) return;
    hz = h;
    each = h > 90 ? 2 : 1;
    good = bad = rest = 0;
    owe = 0;
  }
  float step(double t) {
    double dt = last > 0 ? std::max(0., t - last) : 1 / hz;
    last = t;
    if (dt > .05) {
      owe = 0;
      return .05f;
    }
    const double P = 1 / hz, n = std::max(1., floor(dt / P + .5));
    off += (fabs(dt - n * P) / P - off) * .03;
    if (off > .22) return (float)dt;  // off: how far from the beat it usually is; a machine that keeps no beat gets the plain time
    owe += dt - n * P;
    if (fabs(owe) > 2 * P) {
      owe -= dt - n * P;
      return (float)dt;
    }
    const double fix = clampf((float)(owe * .05), (float)(-.05 * P), (float)(.05 * P));
    owe -= fix;
    return (float)(n * P + fix);
  }
  // ms: what the slower of processor and graphics needed for the picture.
  void cost(float ms) {
    if (hz <= 90) return;
    if (rest > 0) rest--;
    const double P = 1000 / hz;
    if (each == 1) {
      bad = ms > .95 * P ? bad + 3 : std::max(0, bad - 1);
      if (bad > 60) {
        each = 2;
        bad = good = 0;
        rest = 1800;
      }
    } else {
      good = ms < .7 * P ? good + 1 : 0;
      if (good > 120 && rest <= 0) {
        each = 1;
        good = bad = 0;
      }
    }
  }
  // Seconds to hold a finished picture back so that it goes out on the right beat. Whether handing it over waits for the screen differs from system to system:
  // if it does, flip tells where the beat is, and if not, an even distance to the last one has to do; the hair less lets a delay that crept in wear off.
  double wait(double t) {
    double e = (each > 1 || loose) && flip > 0 ? std::max(flip + (each - .45) / hz, due + (each - .002) / hz) : t;
    if (e < t || e - t > .1) e = t;
    due = e;
    return e - t;
  }
  // The picture was handed over from a to b. For a window that nobody sees, and on some systems always, the program is not held up then: it would draw hundreds
  // a second and empty the battery. Half a second of that and the clock keeps the beat, until the screen does again.
  void shown(double a, double b) {
    if (loose) {
      slip = b - a > .0015 ? slip + 1 : 0;
      if (slip > 10) {
        loose = false;
        slip = 0;
      }
    } else {
      slip = b - flip < .7 / hz ? slip + 1 : std::max(0, slip - 1);
      if (slip > 30) {
        loose = true;
        slip = 0;
      }
    }
    flip = b;
  }
};

