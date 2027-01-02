// ============================================================================
//  23. FRONT END
//      The title over a flight through the city, the pause menu with its
//      pages, the options and the count of what the player has been up to.
//      Everything works from the keyboard and with the mouse.
// ============================================================================


struct Tally {  // since the game was started
  double way[4] = {};
  int stolen = 0, crashes = 0, wrecks = 0, busts = 0, wipes = 0, demolished = 0;
  float air = 0, top = 0;
  long earned = 0, cashWas = 40, damage = 0;
  double secs = 0;
  float airT = 0;
  vec3 last;
  bool seeded = false;
  float hitT = 9;
  int takenVeh = -1;
  uint32_t takenGen = 0;  // way: metres on foot, on the board, at the wheel, on two wheels
  void step(float dt) {
    secs += dt;
    hitT += dt;
    if (gDestruct.pendingDamage > 0) {
      damage += gDestruct.pendingDamage;
      gDestruct.pendingDamage = 0;
    }
    if (gDestruct.pendingBuildings > 0) {
      demolished += gDestruct.pendingBuildings;
      gDestruct.pendingBuildings = 0;
    }
    float d = len(flat(hero.p - last));
    if (seeded && d < 3) way[hero.mode == PM_BOARD ? 1 : hero.mode == PM_CAR ? 2 : hero.mode == PM_BIKE ? 3 : 0] += d;
    last = hero.p;
    seeded = true;
    if (hero.cash > cashWas) earned += hero.cash - cashWas;
    cashWas = hero.cash;
    if (hero.riding()) top = std::max(top, len(hero.v) * 2.237f);
    for (auto &e : gEvents.last) {
      if (e.type == EV_ENTER && e.by == 0 && e.who >= 0 && (e.who != takenVeh || cars.v[e.who].gen != takenGen)) {
        stolen++;
        takenVeh = e.who;
        takenGen = cars.v[e.who].gen;
      }
      if (e.type == EV_CRASH && hero.riding() && e.who == hero.veh && e.mag > 4 && hitT > .8f) {
        crashes++;
        hitT = 0;
      }
      if (e.type == EV_WRECKED && e.by == 0) {
        wrecks++;
        damage += 12000;
      }
      if (e.type == EV_PROP && e.who >= 0 && e.who < (int)W.props.size() && (e.by == 0 || len2(flat(e.p - hero.p)) < 100)) damage += 250;
      if (e.type == EV_WASTED) wipes++;
      if (e.type == EV_BUSTED) busts++;
    }
    bool up = false;
    if (hero.mode == PM_BOARD)
      up = sk8.st == SK_AIR;
    else if (hero.riding() && hero.veh >= 0) {
      const Vehicle &c = cars.v[hero.veh];
      up = !(c.contact[0] || c.contact[1] || c.contact[2] || c.contact[3]) && len(c.v) > 3;
    }
    if (up) {
      airT += dt;
      if (airT > .35f) air = std::max(air, airT);
    } else
      airT = 0;
  }
};

struct Front {
  enum Page { HOME, KEYS, OPTIONS, STATS, CHART, RESIDENCE, OUTFIT, SELECT } page = HOME;
  static const int STAT_TAB_N = 3;
  int sel = 0, opt = 0, tab = GU_FOOT, statTab = 0;
  float t = 0, pageT = 0;
  bool quit = false, title = true, direct = false, asked = false;
  Tally tally;  // asked: QUIT in the middle of a game wants a second press. direct: the map was opened from the game and closes back into it
  bool shake = true, invert = false, showFps = false, compass3d = true, lowEffects = false;
  int gain = 2, sky = 0, fpsLimit = 2, fsrMode = 1;  // fsrMode: 0=native, 1=auto, 2=performance
  enum Wx { WX_CLEAR, WX_DRIZZLE, WX_RAIN, WX_FOG, WX_N };
  Wx wx = WX_CLEAR;
  float wxT = -1, wxRain = 0, wxWet = 0, wxFog = 0;  // dynamic weather ("AS IT COMES")
  int wxAge[WX_N] = {};
  Rng wxRng{20021015u};
  float fpsNow = 0, frameMsNow = 0;
  static int fpsLimitHz(int i);
  float renderScale(int pw) const {
    if (fsrMode == 0) return 1.0f;
    if (fsrMode == 2) return clampf(1360.0f / std::max(1, pw), 0.50f, 0.67f);
    return std::min(1.0f, 1700.0f / std::max(1, pw));
  }
  float startHour = 17.1f;  // options
  vec2 mouse{-1, -1};
  bool moved = false, press = false, click = false;
  float refillFlash = 0;
  float wheel = 0;  // from the window, in canvas units
  static float gainOf(int i);
  void tick_(float p = 1.6f) { snd.play(SX_CLICK, .30f, 0, p); }
  void point(float x, float y);

  // ---- a flight over the city ----
  struct Leg {
    vec3 e0, e1, a0, a1;
    float fov, hour, len;
  };
  int leg = -1;
  float legT = 0;
  vec3 focus{-33, 0, -1};
  static const std::vector<Leg> &legs();
  View fly(float dt);
  void leave();

  void wxSet(Wx next, float dur);
  void wxNext();

  void apply(float dt, bool playing = true);
  static int dayPart(float h);
  void option(int i, int d);
  static const int OPT_N = 11;
  std::string optValue(int i) const;

  // ---- handling. Returns what the game should do ----
  enum Act { NOTHING, RESUME };
  struct Spot {
    float x, y, w, h;
    int id;
  };
  std::vector<Spot> spots;  // spots: what the mouse can hit, as drawn last
  std::vector<std::pair<const char *, int>> items() const;
  std::string note(int id) const;
  void go(Page p);
  void openPause();
  void openMap(bool fromGame);
  int over() const;
  // ---- the wardrobe: wardrobe.cpp ----
  // Selection stays local until Apply. The pause input adapters
// already translate sticks, D-pad, mouse and touch into hits and normalized clicks.
int residence = 0, category = 0, row = 0;
PlayerOutfit draft;
float turn = 0;
Target studioTarget;
enum Rack { Style = 5, Color, Logo, Rotate, Reset, Cancel, Apply };
void openResidence(int i);
void selectCategory(int i);
void openWardrobe();
Outfits::Gate lockedGear() const;
Act propertyInput(Input &in,int dy,int dx,bool ok,bool back,int clickId);
void propertyMenu();

void studio(GLuint fb,int w,int h);
  // ---- a list to choose from: selector.cpp ----
  // The screen for a Selector (ui/selector.h). It is opened from the pause menu, or straight from the
// street, where leaving it goes back to the game.
Selector list;
int listTop = 0;
static const int LIST_ROWS = 8;
enum ListSpot { LIST_BACK = 99, LIST_GO = 380, LIST_ROW = 400 };
void openSelector(Selector s, bool fromGame);
Act selectorInput(int dy, bool ok, bool back, int at);
void selectorScreen();
  Act steer(Input &in, float dt);
  float valueX = 0;

  // ---- how it looks ----
  static vec4 C(unsigned h, float a = 1) { return Ink::C(h, a); }
  static void foot(const std::vector<KeyRow> &r);
  void logo(float x, float y, float z, float in);
  void column(float x, float y, float a);
  void header(const char *s, float x, float y);
  void draw(const Snap &s, float dt);
  void keys(float x, float y, float w, float h);
  void options(float x, float y, float w);
  static std::string miles(double m) { return m * 6.2137e-4 < 10 ? fmt("%.2f mi", m * 6.2137e-4) : fmt("%.1f mi", m * 6.2137e-4); }
  static std::string money(long v) { return "$" + commas(v); }
  static std::string clockFmt(double secs);
  struct Progress {
    int jobs = 0, races = 0, spots = 0, flights = 0, bought = 0, tapes = 0, jumps = 0, weapons = 0, adoption = 0;
    bool adoptionOpen = false;
    float pct = 0;
  };
  Progress progress() const;
  void summary(float x, float y, float w);
  void stats(float x, float y, float w);

  void credits(float t);

  GLuint loadBgTex = 0, loadBgVao = 0;
  Prog loadBgProg;

  void drawLoadingBg(float k, GLuint fb, int pw, int ph);

  void loading(float k, GLuint fb, int pw, int ph);

  void paint(bool play, bool tape, const Snap &s, const View &v, float dt, GLuint fb, int pw, int ph);
};
SHARED Front front;
