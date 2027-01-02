// ============================================================================
//  20. HUD
//      Everything over the picture while the game runs. Crate stencil for
//      figures and titles, marker pen for tricks, road-sign letters for
//      places, taxi yellow for what matters. Each corner lays itself out from
//      top to bottom or bottom to top, so nothing lands on anything else.
// ============================================================================

// ---- what every key does, by what the player is doing ----
enum Guide { GU_FOOT, GU_BOARD, GU_BMX, GU_MOTO, GU_CAR, GU_SWIM, GU_TAPE, GU_GLIDE, GU_N };
struct KeyRow {
  const char *k, *d;
};
struct KeyGroup {
  const char *name;
  std::vector<KeyRow> row;
};
struct KeySheet {
  const char *name;
  int icon;
  std::vector<KeyRow> brief;
  std::vector<KeyGroup> all;
};  // brief: the strip at the foot of the screen, most important first
const KeySheet &keySheet(int g);

struct Hud {
  typedef Ink::Fx Fx;
  bool help = false;
  float helpA = 0, t = 0;
  mat4 VP;
  struct Box {
    float x, y, w, h;
  };
  std::vector<Box> busy, was;  // busy: what the HUD has covered this frame, so that speech keeps clear of it
  static vec4 C(unsigned h, float a = 1) { return Ink::C(h, a); }
  static Fx ol(float w, unsigned c = Ink::NIGHT, float drop = 0);
  void take(float x, float y, float w, float h) { busy.push_back({x, y, w, h}); }
  bool project(vec3 p, float &x, float &y) const;
  static bool gun() { return hero.weapon >= WP_PISTOL; }
  static int guide(int mode, int veh);

  static float digitW(Face f, float z);
  static float roll(Face f, float z, float xr, float y, double v, vec4 c, const Fx &fx, const char *sign = "");
  static double chase(double v, double to, float dt, double least = 24);
  static void segments(float x, float y, float w, float h, float v, int n, vec4 on, vec4 off);

  // ---- text with keycaps in it: "Press F to get in", or [SPACE] anywhere ----
  struct Tok {
    std::string s;
    bool key;
    float w;
  };
  static bool isKey(const std::string &w, const std::string &before);
  static std::string gpKey(const std::string &k);
  static std::vector<std::vector<Tok>> set(float z, const std::string &s, float room);
  static float lineW(const std::vector<Tok> &l, float z);
  static void lay(const std::vector<Tok> &l, float x, float y, float z, vec4 c, const Fx &fx = Fx());

  float strip(float cx, float y, float room, const std::vector<KeyRow> &row, float z = 12.5f);
  static float list(int g, float x, float y, float w, float h, float z = 16, bool draw = true);
  void sheet(int g, float a);

  static void sticker(float cx, float cy, float size, int icon, float pop, float tilt = .075f, unsigned face = Ink::CAB, unsigned shadeFace = 0xf09a12,
                      unsigned mark = Ink::NIGHT);

  // ---- the corner that says how you are doing ----
  double cash = 40, cashFrom = 40;
  float cashT = 9, hpA = 1, heatA = 0, starK = 0, coolT = 0, hurtT = 9, heatWas = 0, wantT = 9, clearT = 9, weapT = 9;
  int starsWas = 0, weapWas = 0;
  void corner(float dt);
  long gain = 0;
  float cornerY = 0;

  // ---- the instrument on the right when riding ----
  float dialA = 0, needle = 0, nameT = 9;
  int dialVeh = -1;
  uint32_t dialGen = 0;
  std::string dialName;
  void dial(const Snap &s, float dt);
  void shape(const Vehicle &c, float cx, float cy);

  // ---- where you are, and what you got into ----
  int dist = -1, distNew = -1;
  std::string street, streetNew;
  float distT = 9, streetT = 9, newT = 0, askT = 0, lift = 0;
  static std::string address(const char *n, vec3 p);
  void place(const Snap &s, float dt);

  void balance(float cx, float cy, float r, float b, bool side, const char *lo, const char *hi);
  void around(const Skater &k, const Snap &s);

  // ---- tricks: score at the upper left, the running combo at the foot, shouts in between ----
  double shown = 0;
  float scoreA = 0, scoreT = 99, multKick = 0;
  int mult = 0;
  float score(const Skater &k, const Snap &s, float dt, float y);
  float combo(const Skater &k, float yb, float dt);
  float notes(const Skater &k, float y);
  void drawBanner(float y, const std::string &head, const std::string &sub, vec4 col, float age, float dur, bool marker, bool huge = false,
                  bool bail = false);
  void announce(const Skater &k, float y, float dt);

  // ---- the job: task and hints at the left, figures at the top, titles and talk in the middle ----
  std::string taskSeen, tipSeen;
  int tipCtx = -1;
  float taskT = 9, taskA = 0, tipA = 0, tipIn = 0;
  std::vector<std::vector<Tok>> tipSet;
  float task(float y, float dt);
  float tip(float y, float dt, const std::string &s, float left, bool done);
  std::string toast;
  float toastT = 9;
  int toastIcon = IC_TAPE;
  int camSeen[2] = {0, 0};
  bool musicSeen = true, seeded = false;
  std::string station, song;
  float tuneT = 9;
  void say(const std::string &s, int icon);
  float topCentre(const Snap &s, float dt);
  float talk(float yb, float dt);

  // ---- first steps on the board, one at a time; each line goes away as soon as it has been done ----
  float hintT = 0, hintDone = 0;
  int hint = 0;
  unsigned did = 0;
  std::string coach(const Skater &k, const Snap &s, float dt, bool &done);

  // ---- and a few things worth knowing, each told twice at most and never again once it has been done ----
  enum { L_SWIM, L_HURT, L_SPRAY, L_GUN, L_WALL, L_CAR, L_RADIO, L_BIKE, L_MANUAL, L_MAP, L_N };
  struct Lesson {
    const char *s;
    bool done;
    int told;
    float at;
  };
  Lesson book[L_N] = {{"Swim to a bank or a wall, press SPACE to climb out", false, 0, -999},
                      {"Hurt? Eat a hot dog from a cart", false, 0, -999},
                      {"A spray shop takes the stars off. Look for the blue can on the map", false, 0, -999},
                      {"Hold Q to aim, press J to fire. [1] to [4] change weapons", false, 0, -999},
                      {"Press SPACE at a wall or a fence to climb it", false, 0, -999},
                      {"Press F next to any car to take it", false, 0, -999},
                      {"Press B for the next radio station", false, 0, -999},
                      {"In the air: [S] [W] flip the bike, [J] [K] [L] are tricks", false, 0, -999},
                      {"Hold SHIFT when you land: a manual keeps the combo going", false, 0, -999},
                      {"Press M for the city map: jobs, shops, your own pin", false, 0, -999}};
  int lesson = -1;
  float lessonT = 0, quiet = 0, wallT = 0;
  std::string heard;
  std::string teach(const Skater &k, const Snap &s, float dt, bool &done);

  void bubbles(const Snap &s, const View &v);

  // ---- one frame ----
  float playT = 0, modeT = 0, sceneA = 0, stripA = 1, promptT = 0, prompts = 0, rideA = 0, glideA = 0, stillT = 0, topEndY = 20.f;
  // Session-only coaching. Stop advertising grabs once the player has tried one.
  float bumperHint = 5, releaseHint = 4;
  int guideWas = -1;
  long promptOf = -1, hushed = -1;
  std::string rideName;
  bool stealing = false;
  bool given = false;  // a feature has the whole screen
  void live(const Skater &k, const Snap &s, const View &v, float dt, bool reserveCompass = false);
  void ending();
  void tape(const Replay &r, float dt);

  // ---- No Questions Street Tuning Bay overlay ----
  struct TuneBox {
    float x, y, w, h;
  };
  TuneBox tuneBoxes[Places::TUNE_ITEM_N + 1] = {};
  int tuneBoxAt(vec2 p) const;
  void tuningBay(float dt);
};
SHARED Hud hud;
