// ============================================================================
//  17j. GOLF
//       The game at the Palisade Heights Golf Club: a round of nine holes, a
//       single hole, the range and the practice green. The land is in
//       core/golf_course.inl, how the ball flies and everything one sees of it
//       in gameplay/golf_game.cpp.
// ============================================================================

struct GolfSaved {
  int best[Golf::HOLES] = {}, bestRound = 0, rounds = 0, aces = 0, range = 0;  // strokes, 0 for never; range: points with ten balls
  uint64_t member = 0;
  template <class V>
  void each(V &v) {
    v.row("golf_best", best, Golf::HOLES, 0, 99);
    v.num("golf_round", bestRound, 0, 999);
    v.num("golf_rounds", rounds, 0, 1e6);
    v.num("golf_aces", aces, 0, 1e6);
    v.num("golf_range", range, 0, 1e5);
    v.set("golf_member", member, 1);
  }
  void mend() {}
};
struct GolfGame : Feature, GolfSaved {
  using Saved = GolfSaved;
  static constexpr unsigned COL = 0x6fce5a;
  static constexpr int FEE = 40, BUCKET = 10;
  enum Kind { NONE, ROUND, ONE, RANGE, GREEN };
  enum Phase { WALK, AIM, UP, DOWN, FLY, TOLD };  // on his way to the ball; over it; the meter rising, falling; the ball moving; what came of it
  Kind kind = NONE;
  Phase phase = WALK;
  int hole = 0, strokes = 0, card[Golf::HOLES] = {}, club = 0, balls = 0, points = 0, sunk = 0;
  float t = 0, aim = 0, meter = 0, power = 0, miss = 0, swing = 0, size = 0, scale = 20, quitT = 0, sureT = 0, last = 0;  // scale: metres for a full putt
  bool teed = false, holed = false, done = false, peek = false, struck = false, perfect = false;
  vec3 ball, from, wind;  // where it lies, and where this stroke began
  GolfBall shot;
  std::string told, toldSub;
  unsigned toldCol = COL;

  // ---- numbers ----
  static int par();
  int parSoFar() const, total() const;
  static const char *called(int strokes, int par);
  static float speedFor(int club, float metres);  // how fast the ball leaves for that distance on the flat
  // A ball just struck from there to roll out after so many metres. m: how badly, -2 (hook) .. 2 (slice), 0 clean. hole: see GolfBall
  static GolfBall launch(vec3 from, float aim, int club, float metres, float m, Golf::Lie lie, vec3 wind, int hole, vec2 cup);
  static int clubFor(Golf::Lie l, float metres, float skill = 1);
  vec2 pin() const;
  float toPin() const { return sqrtf(Golf::Land::len2(pin() - vec2{ball.x, ball.z})); }
  Golf::Lie lie() const;
  static float lieFactor(Golf::Lie l, int club);
  float reach(int c) const { return c == GOLF_PUTTER ? scale : GOLF_CLUB[c].reach * lieFactor(lie(), c); }
  float need() const;  // the power that would reach the pin on still air, with the climb counted in

  // ---- what happens ----
  bool playing() const { return kind != NONE; }
  bool over() const { return kind != NONE && phase != WALK; }  // he stands over the ball or watches it
  void begin(Kind k, int h);
  void end();
  void tee(int h);
  void address();
  void away();
  void choose();
  void strike();
  void came(GolfBall::End e);
  void next();
  void finished();
  static vec3 relief(vec3 p, vec2 pin);
  static vec3 shopAt();
  static vec3 matAt(int i);
  void offers(bool able);
  void over(float dt);
  void stand();

  void step(float dt, bool able, bool roaming);
  void early(float);
  bool busy() const { return over(); }
  bool film(View &v) const;
  void draw(MB &b, const Snap &s, const View &v) const;
  void show(Snap &s) const;
  bool hud(const Snap &s, float dt) const;
  std::vector<FeatureStat> stats() const;
  void loaded() {
    kind = NONE;
    phase = WALK;
  }

 private:
  mutable vec3 eye, at;  // the camera, which glides
  mutable float camT = -9, fov = .9f;
  mutable Phase camOf = WALK;
  mutable std::deque<vec3> trail;
  void holeMap(float x, float y, float w, float h) const;
  void cardSheet(float a) const;
  void meterBar() const;
  void keysRow() const;
};
SHARED GolfGame golf;
void golfBallArt(MB &b, vec3 p, const View &v);
void golfBallHeard(GolfBall &b);  // the sounds and the dust of where it has just been
