// ============================================================================
//  23. FRONT END
//      The title over a flight through the city, the pause menu with its
//      pages, the options and the count of what the player has been up to.
//      Everything works from the keyboard and with the mouse.
// ============================================================================

#include "loading_preview.h"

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
  bool shake = true, invert = false, showFps = false, compass3d = true;
  int gain = 2, sky = 0, fpsLimit = 2;
  enum Wx { WX_CLEAR, WX_DRIZZLE, WX_RAIN, WX_FOG, WX_N };
  Wx wx = WX_CLEAR;
  float wxT = -1, wxRain = 0, wxWet = 0, wxFog = 0;  // dynamic weather ("AS IT COMES")
  int wxAge[WX_N] = {};
  Rng wxRng{20021015u};
  float fpsNow = 0, frameMsNow = 0;
  static int fpsLimitHz(int i) {
    static const int F[] = {30, 40, 60, 90, 120, 0};
    return F[i >= 0 && i < 6 ? i : 2];
  }
  float startHour = 17.1f;  // options
  vec2 mouse{-1, -1};
  bool moved = false, press = false, click = false;
  float refillFlash = 0;
  float wheel = 0;  // from the window, in canvas units
  static float gainOf(int i) {
    static const float g[] = {.5f, .75f, 1, 1.4f, 2};
    return g[i];
  }
  void tick_(float p = 1.6f) { snd.play(SX_CLICK, .30f, 0, p); }
  void point(float x, float y) {
    vec2 q{x * ink.H * ink.pw / std::max(1, ink.ph), y * ink.H};
    if (len(q - mouse) > .3f) {
      mouse = q;
      moved = true;
    }
  }  // x and y as shares of the picture

  // ---- a flight over the city ----
  struct Leg {
    vec3 e0, e1, a0, a1;
    float fov, hour, len;
  };
  int leg = -1;
  float legT = 0;
  vec3 focus{-33, 0, -1};
  static const std::vector<Leg> &legs() {
    static const std::vector<Leg> L = {
        {{-812, 21, 420}, {-742, 33, -150}, {-330, 74, 90}, {-140, 92, -420}, .92f, 18.75f, 13},  // up the Hudson, past the ship and the piers
        {{bwayX(330) + 6, 9, 372}, {bwayX(60), 26, 96}, {bwayX(60) - 2, 32, 60}, {bwayX(-160) - 8, 34, -170}, 1.05f, 21.3f, 12},  // Times Square after dark
        {{-452, 60, -694}, {-905, 80, -728}, {-900, 58, -775}, {-1500, 72, -772}, .95f, 18.95f, 13},                              // the bridge, into the sunset
        {{505, 74, -1290}, {600, 112, -960}, {620, 66, -700}, {700, 84, 100}, .90f, 18.4f, 12},  // the park and the wall of towers behind it
        {{1120, 34, 384}, {700, 11, 381}, {500, 26, 380}, {-300, 34, 376}, .82f, 18.9f, 12}};    // 42nd Street, straight into the sun
    return L;
  }
  // Called once per frame on the title. Cuts happen in the dark, where a moment's wait for the new surroundings does not show.
  View fly(float dt) {
    const auto &L = legs();
    legT += dt;
    if (leg < 0 || legT >= L[leg].len) {
      leg = (leg + 1) % (int)L.size();
      legT = 0;
      const Leg &l = L[leg];
      focus = {(l.e0.x + l.a0.x) * .5f, 0, (l.e0.z + l.a0.z) * .5f};
      gEnv.hour = l.hour;
      W.stream(focus, {0, 0, 0}, true);
    }
    const Leg &l = L[leg];
    float u = legT / l.len, w = u + .06f * sinf(u * TAU);
    View v;
    v.eye = lerp(l.e0, l.e1, w);
    v.at = lerp(l.a0, l.a1, w) + vec3{0, 1.2f * sinf(t * .5f), 0};
    v.fov = l.fov;
    v.roll = .012f * sinf(t * .37f);
    v.fade = sat(legT * 1.5f) * sat((l.len - legT) * 1.8f);
    vec3 d = norm(flat(v.at - v.eye));
    focus = flat(v.eye) + d * std::min(70.f, len(flat(v.at - v.eye)) * .5f);
    gEnv.hour = l.hour;
    return v;
  }
  void leave() {
    title = false;
    leg = -1;
    gEnv.hour = startHour;
    wxRng = Rng((uint32_t)(t * 1000.f) ^ (uint32_t)(startHour * 4096.f) ^ 0x2002u);
    wxSet(WX_CLEAR, wxRng.r(120.f, 210.f));
    W.stream(hero.p, {0, 0, 0}, true);
    hud.t = hud.playT = 0;
    hud.guideWas = -1;
  }  // from the title into the game

  // ---- dynamic weather ("AS IT COMES") ----
  void wxSet(Wx next, float dur) {
    wx = next;
    wxT = dur;
    for (int i = 0; i < WX_N; i++) wxAge[i] = i == next ? 0 : wxAge[i] + 1;
    switch (next) {
      case WX_CLEAR:
        wxRain = 0;
        wxWet = 0;
        wxFog = 0;
        break;
      case WX_DRIZZLE:
        wxRain = wxRng.r(.32f, .48f);
        wxWet = wxRng.r(.55f, .75f);
        wxFog = wxRng.r(.10f, .20f);
        break;
      case WX_RAIN:
        wxRain = wxRng.r(.78f, .92f);
        wxWet = 1.f;
        wxFog = wxRng.r(.18f, .30f);
        break;
      case WX_FOG:
        wxRain = 0;
        wxWet = wxRng.r(.18f, .32f);
        wxFog = wxRng.r(.58f, .78f);
        break;
      default:
        break;
    }
  }
  void wxNext() {
    const float h = fmodf(gEnv.hour + 24, 24.f);
    const bool mistyHour = h < 9.5f || h > 21.5f;  // dawn, early morning and late night favor Hudson mist
    static const float M[WX_N][WX_N] = {
        {0.0f, 0.50f, 0.18f, 0.32f},  // from CLEAR
        {0.34f, 0.0f, 0.44f, 0.22f},  // from DRIZZLE
        {0.20f, 0.50f, 0.0f, 0.30f},  // from RAIN
        {0.62f, 0.30f, 0.08f, 0.0f},  // from FOG
    };
    float w[WX_N], sum = 0;
    for (int i = 0; i < WX_N; i++) {
      w[i] = M[wx][i];
      if (i == WX_FOG) w[i] *= mistyHour ? 1.65f : .75f;
      if (w[i] > 0 && wxAge[i] >= 3) w[i] *= 1.f + .55f * (wxAge[i] - 2);
      sum += w[i];
    }
    float pick = wxRng.r(0, sum), acc = 0;
    Wx next = WX_CLEAR;
    for (int i = 0; i < WX_N; i++) {
      acc += w[i];
      if (pick <= acc) {
        next = (Wx)i;
        break;
      }
    }
    static const float LO[WX_N] = {210, 90, 95, 115}, HI[WX_N] = {370, 175, 175, 200};
    wxSet(next, wxRng.r(LO[next], HI[next]));
  }

  // ---- what the options do ----
  void apply(float dt, bool playing = true) {
    t += dt;
    auto to = [&](float &v, float w, float k) { v = v < w ? std::min(w, v + k * dt) : std::max(w, v - k * dt); };
    if (sky) {
      to(gEnv.rain, sky == 2 ? .85f : 0, .25f);
      to(gEnv.wet, sky == 2 ? 1.f : 0, sky == 2 ? .10f : .03f);
      to(gEnv.fog, sky == 3 ? .75f : 0, .15f);
      return;
    }
    if (title) {
      to(gEnv.rain, 0, .25f);
      to(gEnv.wet, 0, .06f);
      to(gEnv.fog, 0, .15f);
      return;
    }
    if (!playing) return;
    if (wxT < 0) wxSet(WX_CLEAR, wxRng.r(120.f, 210.f));
    if ((wxT -= dt) <= 0) wxNext();
    to(gEnv.rain, wxRain, .035f);
    to(gEnv.wet, wxWet, gEnv.wet < wxWet ? .025f : .008f);
    to(gEnv.fog, wxFog, .015f);
  }
  static int dayPart(float h) {
    h = fmodf(h + 24, 24.f);
    return h < 5 ? 6 : h < 7.5f ? 0 : h < 11 ? 1 : h < 14 ? 2 : h < 17.6f ? 3 : h < 19.6f ? 4 : h < 23 ? 5 : 6;
  }
  void option(int i, int d) {
    static const float H[] = {6.2f, 9, 12.5f, 16, 18.4f, 21.3f, .5f};
    if (!d) d = 1;
    tick_(d > 0 ? 1.8f : 1.5f);
    switch (i) {
      case 0:
        snd.music = !snd.music;
        break;
      case 1:
        shake = !shake;
        break;
      case 2:
        invert = !invert;
        break;
      case 3:
        gain = (gain + d + 5) % 5;
        break;
      case 4: {
        float &h = title ? startHour : gEnv.hour;
        h = H[(dayPart(h) + d + 7) % 7];
      } break;
      case 5:
        sky = (sky + d + 4) % 4;
        break;
      case 6:
        showFps = !showFps;
        break;
      case 7:
        fpsLimit = (fpsLimit + d + 6) % 6;
        break;
      case 8:
        compass3d = !compass3d;
        break;
    }
  }
  static const int OPT_N = 9;
  std::string optValue(int i) const {
    static const char *D[] = {"DAWN", "MORNING", "NOON", "AFTERNOON", "GOLDEN HOUR", "NIGHT", "MIDNIGHT"}, *S[] = {"AS IT COMES", "CLEAR", "RAIN", "FOG"},
                      *G[] = {"SLOW", "EASY", "NORMAL", "QUICK", "FAST"}, *F[] = {"30 FPS", "40 FPS", "60 FPS", "90 FPS", "120 FPS", "UNLIMITED"};
    return i == 0   ? snd.music ? "ON" : "OFF"
           : i == 1 ? shake ? "ON" : "OFF"
           : i == 2 ? invert ? "ON" : "OFF"
           : i == 3 ? G[gain]
           : i == 4 ? D[dayPart(title ? startHour : gEnv.hour)]
           : i == 5 ? S[sky]
           : i == 6 ? showFps ? "ON" : "OFF"
           : i == 7 ? F[fpsLimit]
                    : compass3d ? "ON" : "OFF";
  }

  // ---- handling. Returns what the game should do ----
  enum Act { NOTHING, RESUME };
  struct Spot {
    float x, y, w, h;
    int id;
  };
  std::vector<Spot> spots;  // spots: what the mouse can hit, as drawn last
  std::vector<std::pair<const char *, int>> items() const {
    if (!title) {
      std::vector<std::pair<const char *, int>> choices = {{"RESUME", 0}, {"MAP", 1}};
      if (missions.flights || missions.lastFlight >= 0) choices.push_back({"FLIGHT SCHOOL", 9});
      choices.insert(choices.end(), {{"CONTROLS", 2}, {"STATS", 3}, {"OPTIONS", 4}});
      if (missions.story && missions.cur >= 0 && !missions.talking() && !places.busy())
        choices.push_back({asked && sel == (int)choices.size() ? "CANCEL JOB?" : "CANCEL JOB", 8});
      choices.push_back({!asked || sel != (int)choices.size() ? "QUIT" : saves.lost ? "QUIT AND LOSE IT?" : "SAVE AND QUIT?", 5});
      return choices;
    }
    if (saves.held.begun()) return {{"CONTINUE", 6}, {asked ? "START OVER?" : "NEW GAME", 7}, {"CONTROLS", 2}, {"OPTIONS", 4}, {"QUIT", 5}};
    return {{"PLAY", 0}, {"CONTROLS", 2}, {"OPTIONS", 4}, {"QUIT", 5}};
  }
  // The small print under an entry of the column.
  std::string note(int id) const {
    if (page != HOME) return "";
    if (id == 6) return Saves::line(saves.held);
    if (!asked) return "";
    if (id == 7) return "The new game takes the place of the saved one.";
    if (id == 5 && !title && sel == (int)items().size() - 1)
      return saves.lost          ? "The save file cannot be written on this device."
             : missions.cur >= 0 ? "The job you are on starts over next time."
                                 : "Next time you start at home, with all you have.";
    return "";
  }
  void go(Page p) {
    page = p;
    pageT = refillFlash = 0;
    opt = 0;
    asked = false;
    if (p == KEYS) tab = title ? GU_FOOT : hud.guide(hero.mode, hero.veh) % GU_N;
  }
  void openPause() {
    title = false;
    direct = false;
    sel = 0;
    statTab = 0;
    go(HOME);
    hud.help = false;
  }
  void openMap(bool fromGame) {
    hud.book[Hud::L_MAP].done = true;
    title = false;
    direct = fromGame;
    go(CHART);
    chart.open(hero.p);
    mouse = {-1, -1};
  }
  int over() const {
    for (auto &s : spots)
      if (mouse.x >= s.x && mouse.x < s.x + s.w && mouse.y >= s.y && mouse.y < s.y + s.h) return s.id;
    return -1;
  }
  #include "wardrobe.inl"
  #include "selector.inl"
  Act steer(Input &in, float dt) {
    pageT += dt;
    refillFlash = std::max(0.f, refillFlash - dt);
    const bool mv = moved, ck = click;
    const float wh = wheel;
    moved = click = false;
    wheel = 0;
    bool ok = in.hit[K_OK] || (in.hit[K_OLLIE] && page != CHART) || in.hit[K_ACT] * (page != CHART),
         esc = in.hit[K_PAUSE] || (page != HOME && page != CHART && in.hit[K_HELP]);
    int dy = in.hit[K_DOWN] - in.hit[K_UP], dx = in.hit[K_RIGHT] - in.hit[K_LEFT];
    Act act = NOTHING;
    if (in.hit[K_MUSIC]) option(0, 1);
    if (ck && !title && page == HOME && !asked && mouse.x >= ink.W - 64 && mouse.y >= ink.H - 64) {
      hero.hp = hero.armor = 1;
      for (int w = WP_BAT; w < WP_N; ++w) {
        hero.has[w] = true;
        hero.ammo[w] = MAX_AMMO;
      }
      snd.play(SX_CHECKPOINT, 1.f, 0, 1.15f);
      refillFlash = .35f;
      return NOTHING;
    }
    int at = over();
    if (page == RESIDENCE || page == OUTFIT)
      return propertyInput(in,dy,dx ? dx : wh>0 ? -1 : wh<0 ? 1 : 0,ok,esc,ck ? at : -1);
    if (ok && page == SELECT) in.down[K_OLLIE] = false;  // not a brake, once back in the street
    if (page == SELECT) return selectorInput(dy ? dy : wh > 0 ? -1 : wh < 0 ? 1 : 0, ok, esc, ck ? at : -1);
    if (page == CHART) {
      if (esc || in.hit[K_METHOD] || in.hit[K_HELP]) {
        tick_(1.3f);
        if (direct) return RESUME;
        go(HOME);
        return NOTHING;
      }
      if (in.hit[K_RESET]) {
        chart.look = {hero.p.x, hero.p.z};
        chart.cur = {ink.W * .5f, ink.H * .5f};
      }
      vec2 m{clampf((float)(in.down[K_RIGHT] - in.down[K_LEFT]) + in.lx, -1.f, 1.f),
             clampf((float)(in.down[K_DOWN] - in.down[K_UP]) - in.ly, -1.f, 1.f)};
      float zm = clampf((float)(in.down[K_ACT] - in.down[K_Q]) + (in.rt - in.lt), -1.f, 1.f);
      int s = chart.steer(dt, m, zm, wh, mouse, mv, press, ck, in.hit[K_OK] || in.hit[K_OLLIE], in.hit[K_ENTER], in.hit[K_T], in.hit[K_V]);
      if (s == 3) {
        snd.play(SX_TAPE, .4f, 0, 1.3f);
        return RESUME;
      }
      if (s == 8) {
        missions.deliverOwnedRide(hero.p, false, "MURRAY'S DELIVERY");
        return RESUME;
      }
      if (s == 7) {
        tick_(1.3f);
        if (direct) return RESUME;
        go(HOME);
        return NOTHING;
      }
      if (s) snd.play(SX_CLICK, .5f, 0, s == 1 ? 1.2f : s == 5 ? 1.4f : .8f);
      return NOTHING;
    }
    if (page == HOME) {
      auto it = items();
      int n = (int)it.size();
      if (dy) {
        sel = (sel + dy + n) % n;
        asked = false;
        tick_();
      }
      if (mv && at >= 0 && at < n && at != sel) {
        sel = at;
        asked = false;
        tick_();
      }
      sel = std::min(sel, n - 1);
      if (ck && at >= 0 && at < n) {
        asked = asked && at == sel;
        sel = at;
        ok = true;
      }
      if (esc && !title) return RESUME;
      if (esc) asked = false;
      if (ok) {
        in.down[K_OLLIE] = false;
        snd.play(SX_TAPE, .35f, 0, 1.5f);
        switch (it[sel].second) {
          case 0:
            act = RESUME;
            break;
          case 1:
            openMap(false);
            break;
          case 2:
            go(KEYS);
            break;
          case 3:
            go(STATS);
            break;
          case 4:
            go(OPTIONS);
            break;
          case 9: {
            const int was = sel;
            openSelector(flightSelector(), false);
            sel = was;  // so that Back lands on the entry it came from
          } break;
          case 8:
            if (asked) {
              missions.cancelStory();
              return RESUME;
            }
            asked = true;
            break;
          case 6:
            saves.resume();
            act = RESUME;
            break;
          case 7:
            if (asked) {
              saves.anew();
              act = RESUME;
            }
            asked = true;
            break;
          default:
            quit = title || asked;
            asked = true;
        }
      }
      return act;
    }
    if (page == KEYS) {
      if (dx) {
        tab = (tab + dx + GU_N) % GU_N;
        tick_();
      }
      if (ck && at >= 100 && at < 100 + GU_N) {
        tab = at - 100;
        tick_();
      }
    }
    if (page == STATS) {
      if (dx) {
        statTab = (statTab + dx + STAT_TAB_N) % STAT_TAB_N;
        tick_();
      }
      if (ck && at >= 300 && at < 300 + STAT_TAB_N) {
        statTab = at - 300;
        tick_();
      }
    }
    if (page == OPTIONS) {
      if (dy) {
        opt = (opt + dy + OPT_N) % OPT_N;
        tick_();
      }
      if (mv && at >= 200 && at < 200 + OPT_N) opt = at - 200;
      if (dx)
        option(opt, dx);
      else if (ok)
        option(opt, 1);
      else if (ck && at >= 200 && at < 200 + OPT_N) {
        opt = at - 200;
        option(opt, mouse.x < valueX ? -1 : 1);
      }
    }
    if (esc || (ck && at == 99) || (page != OPTIONS && ok)) {
      go(HOME);
      tick_(1.3f);
    }
    return NOTHING;
  }
  float valueX = 0;

  // ---- how it looks ----
  static vec4 C(unsigned h, float a = 1) { return Ink::C(h, a); }
  static void foot(const std::vector<KeyRow> &r) {
    float x = 60, y = ink.H - 36;
    for (auto &e : r) {
      x += ink.keys(x, y, e.k, 13) + 8;
      ink.text(FN_BODY, 16, x, y, C(Ink::PAPER), e.d, -1, Hud::ol(1.6f));
      x += ink.width(FN_BODY, 16, e.d) + 22;
    }
  }
  void logo(float x, float y, float z, float in) {  // the name of the game
    Ink::Turn r(ink, x, y, -.045f);
    const float w = ink.width(FN_STEN, z, "GRIDLOCK"), a = sat(in * 2);
    ink.spray(x + w + z * .72f, y - z * .02f, z * 1.30f, C(Ink::STOP, a), .35f);
    ink.spray(x + w + z * 1.5f, y + z * .34f, z * .62f, C(Ink::STOP, .9f * a), .8f);
    ink.brush(x - z * .28f, y - z * .60f, w + z * .62f, z * 1.16f, C(Ink::NIGHT, .88f * a), .58f, .99f * smooth(0, .45f, in));
    Ink::Fx f;
    f.ol = z * .052f;
    f.oc = C(Ink::NIGHT);
    f.drop = z * .055f;
    f.wear = z * .011f;
    f.low = C(0xf08c12);
    ink.text(FN_STEN, z, x, y, C(0xffd23e, smooth(.12f, .5f, in)), "GRIDLOCK", -1, f);
    {
      Ink::Turn q(ink, x + w, y, -.09f, lerp(1.5f, 1, smooth(.4f, .7f, in)));
      Ink::Fx g;
      g.ol = z * .055f;
      g.oc = C(Ink::NIGHT);
      g.drop = z * .05f;
      ink.text(FN_MARK, z * .90f, x + w * 1.03f, y + z * .10f, C(0xffffff, smooth(.4f, .6f, in)), "'02", -1, g);
    }
    float cw = (w + z * .1f) * smooth(.3f, .9f, in);
    ink.checkRow(x - 2, y + z * .60f, std::max(2.f, cw), z * .058f, a);
  }
  void column(float x, float y, float a) {
    Ink::Dim d(ink, a);
    auto it = items();
    float yy = y;
    for (int i = 0; i < (int)it.size(); i++) {
      const std::string small = note(it[i].second);
      bool on = i == sel && page == HOME, here = i == sel && page != HOME;
      float w = ink.width(FN_STEN, 36, it[i].first), in = smooth(.03f * i, .18f + .03f * i, title ? t - .7f : pageT + (page == HOME ? 0 : 9)),
            xx = x - 36 * (1 - in);
      Ink::Dim q(ink, in);
      if (on) {
        ink.brush(xx - 88, yy - 28, w + 186, 56, C(Ink::CAB), .13f + i * .17f, .98f);
        ink.text(FN_STEN, 38, xx, yy, C(Ink::NIGHT), it[i].first);
      } else
        ink.text(FN_STEN, 36, xx, yy, C(here ? Ink::CAB : Ink::PAPER, page == HOME || here ? 1 : .55f), it[i].first, -1, Hud::ol(2.6f, Ink::NIGHT, 2));
      if (page == HOME) spots.push_back({x - 26, yy - 25, 260, 50, i});
      if (!small.empty()) {
        ink.fit(FN_BODY, 17, xx, yy + 38, C(Ink::PAPER, .92f), small, ink.W - x - 20, -1, Hud::ol(2));
        yy += 26;
      }
      yy += 50;
    }
  }
  void header(const char *s, float x, float y) {
    Ink::Turn r(ink, x, y, -.03f);
    float w = ink.width(FN_STEN, 58, s);
    ink.brush(x - 96, y - 43, w + 226, 86, C(Ink::CAB), .37f, .98f * smooth(0, .16f, pageT + .06f));
    ink.text(FN_STEN, 58, x, y, C(Ink::NIGHT), s);
  }
  void draw(const Snap &s, float dt) {
    const float W_ = ink.W, H = ink.H;
    spots.clear();
    if (page == RESIDENCE || page == OUTFIT) return propertyMenu();
    if (page == SELECT) return selectorScreen();
    if (page == CHART) {
      chart.big(s, dt);
      return;
    }
    if (title) {
      float a = smooth(0, .8f, t);
      ink.side(0, 0, W_ * .62f, H, C(Ink::NIGHT, .66f * a), C(Ink::NIGHT, 0));
      ink.grad(0, H - 150, W_, 150, C(Ink::NIGHT, 0), C(Ink::NIGHT, .7f * a));
    } else {
      ink.box(0, 0, W_, H, 0, C(Ink::NIGHT, .40f));
      ink.side(0, 0, W_ * .75f, H, C(Ink::NIGHT, .72f), C(Ink::NIGHT, 0));
    }
    const float bx = 392, bw = std::min(W_ - bx - 44, 900.f), by = title ? (page == OPTIONS ? 204.f : 262.f) : (page == OPTIONS ? 132.f : 160.f),
                bh = std::min(H - by - 74, page == OPTIONS ? 86 + OPT_N * 39 - 8.f
                                           : page == STATS ? 446.f
                                                           : 999.f);
    if (title) {
      float z = std::min(142.f, W_ * .105f);
      if (page == HOME) {
        logo(66, 152, z, t * .8f);
        Hud::Fx f = Hud::ol(2);
        f.track = .06f;
        ink.text(FN_CAPS, 19, 70, 152 + z * .60f + 42, C(Ink::PAPER, smooth(.9f, 1.3f, t)), "MIDTOWN MANHATTAN.  ANY SET OF WHEELS.", -1, f);
      } else
        logo(66, 104, z * .72f, 9);
      column(74, page == HOME ? 356 : 300, 1);
    } else {
      header(page == HOME ? "PAUSED" : page == KEYS ? "CONTROLS" : page == STATS ? "STATS" : "OPTIONS", 66, 88);
      column(74, 200, 1);
    }
    if (page == HOME) {
      if (gGamepadActive)
        foot({{"LS", "Choose"}, {"A", "Select"}, title ? KeyRow{"TOUCH", "Works too"} : KeyRow{"B", "Back to the street"}});
      else
        foot({{"W S", "Choose"}, {"ENTER", "Select"}, title ? KeyRow{"MOUSE", "Works too"} : KeyRow{"ESC", "Back to the street"}});
      if (!title && refillFlash > 0) {
        float a = smooth(0, .35f, refillFlash);
        ink.box(0, 0, W_, H, 0, C(0xffedbd, .16f * a));
        ink.grad(0, H - 140, W_, 140, C(Ink::CAB, 0), C(Ink::CAB, .55f * a));
      }
      if (W_ < 660) return;
      if (!title)
        summary(W_ - 340, 200, 296);
      else {
        Hud::Fx f = Hud::ol(2, 0x101010, 1);
        ink.text(FN_TAPE, 19, W_ - 44, H - 36, C(0xf4f4ee, .8f * smooth(1, 1.5f, t)), "OCT 12 2002", 1, f);
      }
      return;
    }
    Ink::Dim in(ink, smooth(0, .12f, pageT));
    ink.plate(bx, by, bw, bh, .88f, 12);
    if (page == KEYS) keys(bx, by, bw, bh);
    if (page == OPTIONS) options(bx, by, bw);
    if (page == STATS) stats(bx, by, bw);
    const char *bk = gGamepadActive ? "B" : "ESC";
    const float bkw = ink.keyW(bk, 11.5f);
    const float ex = bx + bw - bkw - 54;
    ink.text(FN_BODY, 15, ex + bkw + 8, by + 24, C(Ink::PAPER, .8f), "Back");
    ink.key(ex, by + 24, bk, 11.5f);
    spots.push_back({ex - 8, by + 6, bkw + 56, 36, 99});
    if (page == KEYS)
      foot({{gGamepadActive ? "LS" : "A D", "Other vehicles"}, {bk, "Back"}});
    else if (page == STATS)
      foot({{gGamepadActive ? "LS" : "A D", "Other stats"}, {bk, "Back"}});
    else if (page == OPTIONS)
      foot({{gGamepadActive ? "LS" : "W S", "Choose"}, {gGamepadActive ? "LS" : "A D", "Change"}, {bk, "Back"}});
    else
      foot({{bk, "Back"}});
  }
  void keys(float x, float y, float w, float h) {
    const KeySheet &k = keySheet(tab);
    float q = x + 22;
    for (int i = 0; i < GU_N; i++) {
      bool on = i == tab;
      ink.box(q, y + 12, 46, 40, 8, C(on ? Ink::CAB : 0x34313b));
      ink.icon(keySheet(i).icon, q + 23, y + 32, 27, C(on ? Ink::NIGHT : Ink::PAPER));
      spots.push_back({q, y + 10, 50, 44, 100 + i});
      q += 52;
    }
    ink.fit(FN_STEN, 25, q + 14, y + 33, C(Ink::PAPER), k.name, x + w - 100 - q);
    ink.checkRow(x + 22, y + 62, w - 44, 3.6f, .85f);
    float z = 16.5f;
    while (z > 11 && Hud::list(tab, 0, 0, w - 50, h - 92, z, false) > h - 92) z -= .5f;
    Hud::list(tab, x + 26, y + 84, w - 50, h - 92, z);
  }
  void options(float x, float y, float w) {
    const char *N[OPT_N] = {"Music", "Camera shake", "Invert look", gGamepadActive ? "Look speed" : "Mouse speed", "Time of day", "Weather", "Show FPS",
                            "FPS limit", "3D compass"};
    static const int I[OPT_N] = {IC_RADIO, IC_TAPE, IC_CHEV, IC_ARROW, IC_SUN, IC_RAIN, IC_TAPE, IC_WRENCH, IC_ARROW};
    ink.text(FN_STEN, 25, x + 28, y + 32, C(Ink::CAB), "HOW YOU LIKE IT");
    ink.checkRow(x + 22, y + 54, w - 44, 3.6f, .85f);
    const float vw = 236, vx = x + w - vw - 30;
    valueX = vx + vw * .5f;
    for (int i = 0; i < OPT_N; i++) {
      float yy = y + 84 + i * 39;
      bool on = i == opt;
      if (on) ink.box(x + 18, yy - 17.5f, w - 36, 35, 8, C(0x34313b));
      ink.icon(I[i], x + 46, yy, 20, C(on ? Ink::CAB : Ink::PAPER));
      ink.text(FN_BODY, 19.5f, x + 74, yy, C(Ink::PAPER), N[i]);
      ink.box(vx, yy - 13.5f, vw, 27, 6, C(on ? Ink::CAB : 0x24222a));
      ink.text(FN_CAPS, 15.5f, vx + vw * .5f, yy + .5f, C(on ? Ink::NIGHT : Ink::PAPER), optValue(i), 0);
      for (float s : {-1.f, 1.f}) ink.icon(IC_CHEV, vx + vw * .5f + s * (vw * .5f - 15), yy, 11, C(on ? Ink::NIGHT : Ink::DUST), Ink::Fx(), s * PI / 2);
      spots.push_back({x + 18, yy - 19.5f, w - 36, 39, 200 + i});
    }
  }
  static std::string miles(double m) { return m * 6.2137e-4 < 10 ? fmt("%.2f mi", m * 6.2137e-4) : fmt("%.1f mi", m * 6.2137e-4); }
  static std::string money(long v) { return "$" + commas(v); }
  static std::string clockFmt(double secs) {
    int sec = (int)secs;
    return sec >= 3600 ? fmt("%d:%02d:%02d", sec / 3600, sec / 60 % 60, sec % 60) : fmt("%d:%02d", sec / 60, sec % 60);
  }
  struct Progress {
    int jobs = 0, races = 0, spots = 0, flights = 0, bought = 0, tapes = 0, jumps = 0, weapons = 0, adoption = 0;
    bool adoptionOpen = false;
    float pct = 0;
  };
  Progress progress() const {
    Progress p;
    p.jobs = __builtin_popcount(missions.done);
    p.races = __builtin_popcount(missions.raced);
    p.spots = __builtin_popcount(missions.beaten);
    p.flights = __builtin_popcount(missions.flights);
    p.bought = missions.bought;
    p.tapes = places.tapes;
    p.jumps = places.jumps;
    for (int i = 1; i < WP_N; i++)
      if (hero.has[i]) p.weapons++;
    p.adoptionOpen = (missions.done >> 2 & 1) != 0;
    p.adoption = !missions.wanted.empty() ? LIST_N - (int)missions.wanted.size() : 0;
    const int done = p.jobs + p.races + p.spots + p.flights + p.bought + p.tapes + p.jumps;
    const int total = DEF_N + RACE_N + SPOT_N + FLIGHT_N + STOCK_N + TAPE_N + JUMP_N;
    p.pct = total > 0 ? 100.f * (float)done / (float)total : 0.f;
    return p;
  }
  void summary(float x, float y, float w) {
    const Progress p = progress();
    std::vector<std::pair<const char *, std::string>> rows = {
        {"Story jobs", fmt("%d / %d", p.jobs, DEF_N)},
        {"Lost tapes", fmt("%d / %d%s", p.tapes, TAPE_N, places.secretTapes > 0 ? fmt(" (+%d)", places.secretTapes).c_str() : "")},
        {"Stunt jumps", fmt("%d / %d", p.jumps, JUMP_N)},
        {"Cash", money(hero.cash)},
        {"Property dmg", money(tally.damage)},
        {"Time played", clockFmt(tally.secs)},
    };
    if (tally.demolished > 0) rows.push_back({"Buildings down", fmt("%d", tally.demolished)});
    float h = 58 + (int)rows.size() * 29.f;
    ink.plate(x, y - 28, w, h, .80f, 10);
    ink.text(FN_STEN, 20, x + 18, y - 6, C(Ink::CAB), "SO FAR");
    ink.text(FN_STEN, 18, x + w - 18, y - 6, C(p.pct >= 99.9f ? Ink::GO : Ink::PAPER, .9f), fmt("%.0f%%", p.pct), 1);
    ink.checkRow(x + 16, y + 10, w - 32, 3, .8f);
    for (size_t i = 0; i < rows.size(); i++) {
      float yy = y + 34 + (float)i * 29;
      ink.fit(FN_BODY, 17, x + 18, yy, C(Ink::PAPER), rows[i].first, w * .48f);
      ink.fit(FN_STEN, 20, x + w - 18, yy, C(0xffffff), rows[i].second, w * .44f, 1);
    }
    if (!gDash.task.empty()) {
      auto l = ink.wrap(FN_BODY, 18, gDash.task, w - 60);
      float yy = y - 28 + h + 12, hh = 16 + l.size() * 22.f;
      ink.plate(x, yy, w, hh, .80f, 7);
      ink.stripes(x, yy, 9, hh, 0, 11, C(Ink::CAB), C(Ink::NIGHT));
      for (size_t i = 0; i < l.size(); i++) ink.text(FN_BODY, 18, x + 24, yy + 19 + i * 22, C(Ink::PAPER), l[i]);
    }
  }
  void stats(float x, float y, float w) {
    static const int I[STAT_TAB_N] = {IC_CAR, IC_JOB, IC_TAPE};
    static const char *T[STAT_TAB_N] = {"STREET & MAYHEM", "MISSIONS & ACTIVITIES", "COLLECTIBLES & CITY"};
    float q = x + 22;
    for (int i = 0; i < STAT_TAB_N; i++) {
      bool on = i == statTab;
      ink.box(q, y + 12, 46, 40, 8, C(on ? Ink::CAB : 0x34313b));
      ink.icon(I[i], q + 23, y + 32, 26, C(on ? Ink::NIGHT : Ink::PAPER));
      spots.push_back({q, y + 10, 50, 44, 300 + i});
      q += 52;
    }
    ink.fit(FN_STEN, 25, q + 14, y + 33, C(Ink::PAPER), T[statTab], x + w - 110 - q);
    ink.checkRow(x + 22, y + 62, w - 44, 3.6f, .85f);

    const float cw = (w - 56) / 2;
    auto cell = [&](int col, int row, float y0, float step, const char *label, const std::string &val, float frac = -1.f, unsigned barCol = Ink::CAB) {
      float xx = x + 28 + col * cw, yy = y0 + row * step, rw = cw - 26;
      ink.fit(FN_BODY, 17.5f, xx, yy, C(Ink::PAPER), label, rw * .56f);
      ink.fit(FN_STEN, 22, xx + rw, yy, C(frac >= 1.f ? Ink::GO : 0xffffff), val, rw * .42f, 1);
      if (frac >= 0.f) {
        ink.box(xx, yy + 17, rw, 5, 2.5f, C(0x34313b));
        float fw = rw * sat(frac);
        if (fw > 1.f) ink.box(xx, yy + 17, fw, 5, 2.5f, C(frac >= 1.f ? Ink::GO : barCol));
      } else {
        ink.box(xx, yy + 17, rw, 1.2f, 0, C(Ink::DUST, .35f));
      }
    };

    const Progress p = progress();
    if (statTab == 0) {
      const Tally &t = tally;
      const std::pair<const char *, std::string> rows[] = {
          {"Time on the street", clockFmt(t.secs)},
          {"Cash", money(hero.cash)},
          {"Money made", money(t.earned)},
          {"Property damage", money(t.damage)},
          {"Buildings downed", fmt("%d", t.demolished)},
          {"Wrecks", fmt("%d", t.wrecks)},
          {"Crashes", fmt("%d", t.crashes)},
          {"Rides taken", fmt("%d", t.stolen)},
          {"Top speed", fmt("%.0f mph", t.top)},
          {"Biggest jump", fmt("%.1f s", t.air)},
          {"Trick score", commas(sk8.score)},
          {"Best combo", commas(sk8.best)},
          {"Busted", fmt("%d", t.busts)},
          {"Wiped out", fmt("%d", t.wipes)},
      };
      for (int i = 0; i < 14; i++) cell(i % 2, i / 2, y + 88, 36, rows[i].first, rows[i].second);
      float yy = y + 350;
      double all = 1;
      for (double m : tally.way) all += m;
      static const char *N[4] = {"On foot", "On the board", "At the wheel", "On two wheels"};
      static const unsigned K[4] = {0x86c8ff, Ink::GO, Ink::CAB, 0xff7a4a};
      static const int MI[4] = {IC_WALK, IC_BOARD, IC_CAR, IC_MOTO};
      float xx = x + 28, bw = w - 56;
      ink.box(xx, yy, bw, 12, 6, C(0x34313b));
      for (int i = 0; i < 4; i++) {
        float seg = (float)(tally.way[i] / all) * bw;
        if (seg > 1) ink.box(xx, yy, seg, 12, 3, C(K[i]));
        xx += seg;
      }
      float qw = bw / 4;
      for (int i = 0; i < 4; i++) {
        float px = x + 28 + i * qw;
        ink.icon(MI[i], px + 11, yy + 42, 22, C(K[i]));
        ink.fit(FN_BODY, 15, px + 28, yy + 34, C(Ink::PAPER, .85f), N[i], qw - 34);
        ink.text(FN_STEN, 18, px + 28, yy + 52, C(0xffffff), miles(tally.way[i]));
      }
    } else if (statTab == 1) {
      cell(0, 0, y + 96, 52, "Story jobs", fmt("%d / %d", p.jobs, DEF_N), (float)p.jobs / DEF_N, Ink::CAB);
      cell(1, 0, y + 96, 52, "Street races", fmt("%d / %d", p.races, RACE_N), (float)p.races / RACE_N, 0xff7a4a);
      cell(0, 1, y + 96, 52, "Skate spots", fmt("%d / %d", p.spots, SPOT_N), (float)p.spots / SPOT_N, 0xff8ad0);
      cell(1, 1, y + 96, 52, "Flight courses", fmt("%d / %d", p.flights, FLIGHT_N), (float)p.flights / FLIGHT_N, 0x48c4ff);
      cell(0, 2, y + 96, 52, "Murray's Motors", fmt("%d / %d", p.bought, STOCK_N), (float)p.bought / STOCK_N, Ink::CAB);
      cell(1, 2, y + 96, 52, "Adoption list", p.adoptionOpen ? fmt("%d / %d", p.adoption, LIST_N) : "Locked",
           p.adoptionOpen ? (float)p.adoption / LIST_N : -1.f, 0x4aa8ff);
      cell(0, 3, y + 96, 52, "Best race lap", missions.best > 0 ? fmt("%.1f s", missions.best) : "--");
      cell(1, 3, y + 96, 52, "Air couriers", fmt("%d", missions.airJobs));
      cell(0, 4, y + 96, 52, "Garage fleet", fmt("%d", (int)missions.owns.size()));
      cell(1, 4, y + 96, 52, "Money spent", money(places.spent));
      std::string footMsg = "Available";
      for (int m = 0; m < DEF_N; ++m)
        if (missions.available(m)) footMsg += std::string("     ") + contactName(m);
      if (p.jobs == DEF_N) footMsg = "All story jobs complete. The block stays.";
      auto countJobs = [](int from, int n) { return __builtin_popcount((missions.done >> from) & ((1u << n) - 1)); };
      std::string arcs = fmt("Main %d/12     Daily Globe %d/3     Ninth Market %d/3     Channel 9 %d/1",
                             countJobs(0,12), countJobs(12,3), countJobs(15,3), countJobs(18,1));
      ink.box(x + 28, y + 362, w - 56, 48, 8, C(0x24222a));
      ink.stripes(x + 28, y + 362, 8, 48, 0, 10, C(Ink::CAB), C(Ink::NIGHT));
      ink.fit(FN_BODY, 16, x + 48, y + 377, C(Ink::PAPER), footMsg, w - 104);
      ink.fit(FN_CAPS, 13, x + 48, y + 397, C(Ink::CAB), arcs, w - 104);
    } else {
      double totalWay = 0;
      for (double m : tally.way) totalWay += m;
      cell(0, 0, y + 84, 38, "Lost tapes", fmt("%d / %d", p.tapes, TAPE_N), (float)p.tapes / TAPE_N, Ink::CAB);
      cell(1, 0, y + 84, 38, "Secret tapes", fmt("%d / %d", places.secretTapes, SECRET_TAPE_N), (float)places.secretTapes / SECRET_TAPE_N, 0xffd24a);
      cell(0, 1, y + 84, 38, "Stunt jumps", fmt("%d / %d", p.jumps, JUMP_N), (float)p.jumps / JUMP_N, 0xffc531);
      cell(1, 1, y + 84, 38, "Smash boards", fmt("%d / %d", freeroam.boardsSmashed, SMASH_BOARD_N), (float)freeroam.boardsSmashed / SMASH_BOARD_N, 0xf5c518);
      cell(0, 2, y + 84, 38, "Speed traps", fmt("%d / %d *", freeroam.totalSpeedStars(), SPEED_TRAP_N * 3), (float)freeroam.totalSpeedStars() / (SPEED_TRAP_N * 3), 0x42b8ff);
      cell(1, 2, y + 84, 38, "Weapons unlocked", fmt("%d / %d", p.weapons, WP_N - 1), (float)p.weapons / (WP_N - 1), 0xff7a4a);
      cell(0, 3, y + 84, 38, "Unique skate lines", fmt("%d", (int)sk8.spots.size()));
      cell(1, 3, y + 84, 38, "Property damage", money(tally.damage));
      cell(0, 4, y + 84, 38, "Buildings downed", fmt("%d", tally.demolished));
      cell(1, 4, y + 84, 38, "Total distance", miles(totalWay));
      cell(0, 5, y + 84, 38, "Money made", money(tally.earned));
      float by_ = y + 316, bw = w - 56;
      ink.text(FN_STEN, 20, x + 28, by_, C(Ink::CAB), "CITY COMPLETION");
      ink.text(FN_STEN, 24, x + 28 + bw, by_, C(p.pct >= 99.9f ? Ink::GO : 0xffffff), fmt("%.1f%%", p.pct), 1);
      ink.box(x + 28, by_ + 18, bw, 14, 7, C(0x34313b));
      float fw = bw * sat(p.pct / 100.f);
      if (fw > 1.f) ink.box(x + 28, by_ + 18, fw, 14, 7, C(p.pct >= 99.9f ? Ink::GO : Ink::CAB));
      std::string bd = fmt("Jobs %d/%d   Tapes %d/%d   Jumps %d/%d   Races %d/%d   Spots %d/%d   Flights %d/%d   Motors %d/%d", p.jobs, DEF_N, p.tapes, TAPE_N,
                           p.jumps, JUMP_N, p.races, RACE_N, p.spots, SPOT_N, p.flights, FLIGHT_N, p.bought, STOCK_N);
      ink.fit(FN_BODY, 15, x + 28, by_ + 52, C(Ink::PAPER, .8f), bd, bw);
    }
  }

  // ---- the end of the story: names, numbers and what is left, rolling past on the right while the game goes on ----
  void credits(float t) {
    struct Row {
      int kind;
      std::string a, b;
    };
    std::vector<Row> l;
    auto big = [&](const char *s) { l.push_back({0, s, ""}); };
    auto row = [&](const std::string &a, const std::string &b) { l.push_back({1, a, b}); };
    auto one = [&](const char *s) { l.push_back({2, s, ""}); };
    auto gap = [&] { l.push_back({3, "", ""}); };
    big("THE BLOCK STAYS");
    one("Four parking spaces. One half pipe.");
    one("No bulldozers.");
    gap();
    big("WITH");
    row("Dex", "as the driver");
    row("Mina", "was right");
    row("Murray", "cried nine times");
    row("Mo", "still short two guys");
    row("Lorraine", "adopted a ferry");
    row("Vic Lazlo", "is editing. Do not call");
    row("Bea, Dot & Fay", "banned from bridge");
    row("Chip", "is learning to push");
    row("Preston Lott", "is looking for a space");
    gap();
    big("THE BILL");
    row("Time on the street", clockFmt(tally.secs));
    row("Money made", money(tally.earned));
    row("Property damage", money(tally.damage));
    if (tally.demolished > 0) row("Buildings downed", fmt("%d", tally.demolished));
    row("Biggest jump", fmt("%.1f s", tally.air));
    row("Top speed", fmt("%.0f mph", tally.top));
    row("Rides taken", fmt("%d", tally.stolen));
    row("Crashes", fmt("%d", tally.crashes));
    row("Wrecks", fmt("%d", tally.wrecks));
    row("Busted", fmt("%d", tally.busts));
    row("Wiped out", fmt("%d", tally.wipes));
    row("Best combo", commas(sk8.best));
    gap();
    big("STILL OUT THERE");
    auto left = [&](const char *n, int a, int b) { row(n, a >= b ? "all of them!" : fmt("%d of %d", a, b)); };
    left("Lost tapes", places.tapes, TAPE_N);
    left("Stunt jumps", places.jumps, JUMP_N);
    left("Skate spots", __builtin_popcount(missions.beaten), SPOT_N);
    left("Street races", __builtin_popcount(missions.raced), RACE_N);
    left("Flight courses", __builtin_popcount(missions.flights), FLIGHT_N);
    left("Murray's Motors", missions.bought, STOCK_N);
    if (!missions.wanted.empty()) left("Adoption list", LIST_N - (int)missions.wanted.size(), LIST_N);
    if (missions.airJobs > 0) row("Air couriers", fmt("%d", missions.airJobs));
    gap();
    one("No quarters were harmed.");
    one("Several were spent.");
    gap();
    big("THANK YOU FOR PLAYING");
    one("The city is yours now.");
    one("Somebody has to skate it.");
    const float w = 390, x = ink.W - w - 26, y0 = 168, y1 = ink.H - 250;
    float y = y1 + 20 - t * 40, a = sat(t * .8f), end = y;
    for (auto &r : l) end += r.kind == 0 ? 46 : r.kind == 3 ? 34 : 28;
    a *= sat((end - y0) / 60);
    if (a <= 0) {
      missions.roll = -1;
      return;
    }
    ink.plate(x, y0 - 10, w, y1 - y0 + 20, .62f * a, 9);
    for (auto &r : l) {
      float h = r.kind == 0 ? 46 : r.kind == 3 ? 34 : 28, m = y + h * .5f, k = a * sat((m - y0 - 8) / 34) * sat((y1 - 8 - m) / 34);
      y += h;
      if (k <= .01f || r.kind == 3) continue;
      if (r.kind == 0)
        ink.fit(FN_STEN, 29, x + w * .5f, m, C(Ink::CAB, k), r.a, w - 40, 0);
      else if (r.kind == 2)
        ink.fit(FN_BODY, 18, x + w * .5f, m, C(Ink::PAPER, k), r.a, w - 40, 0);
      else {
        ink.text(FN_BODY, 17, x + 22, m, C(Ink::PAPER, .8f * k), r.a);
        ink.fit(FN_STEN, 18, x + w - 22, m, C(0xffffff, k), r.b, w - 60 - ink.width(FN_BODY, 17, r.a), 1);
      }
    }
  }

  GLuint loadBgTex = 0, loadBgVao = 0;
  Prog loadBgProg;

  void drawLoadingBg(float k, GLuint fb, int pw, int ph) {
    if (!loadBgTex) {
      glGenTextures(1, &loadBgTex);
      Renderer::tex(TU_A, GL_TEXTURE_2D, loadBgTex);
      glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
      glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, LOAD_PREVIEW_W, LOAD_PREVIEW_H, 0, GL_RGB, GL_UNSIGNED_BYTE, LOAD_PREVIEW_RGB);
      glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
      glGenVertexArrays(1, &loadBgVao);
      static const char *VS = R"GLSL(
out vec2 vUv;
void main() {
  vec2 p = vec2((gl_VertexID == 1) ? 3.0 : -1.0, (gl_VertexID == 2) ? 3.0 : -1.0);
  vUv = vec2(p.x * 0.5 + 0.5, 0.5 - p.y * 0.5);
  gl_Position = vec4(p, 0.0, 1.0);
}
)GLSL";
      static const char *FS = R"GLSL(
in vec2 vUv;
out vec4 o;
uniform sampler2D uBg;
uniform float uK;
uniform vec2 uScale;
void main() {
  float zoom = mix(1.06, 1.00, clamp(uK, 0.0, 1.0));
  vec2 uv = (vUv - 0.5) * uScale / zoom + 0.5;
  vec3 col = texture(uBg, uv).rgb;
  // Gently lift from moody dark-blue haze toward the warm golden-hour menu scene as loading completes.
  float lift = mix(0.68, 0.94, smoothstep(0.0, 1.0, clamp(uK, 0.0, 1.0)));
  vec2 d = (vUv - 0.5) * vec2(1.0, 1.15);
  float vig = 1.0 - smoothstep(0.32, 0.92, length(d)) * 0.42;
  col *= lift * vig;
  o = vec4(col, 1.0);
}
)GLSL";
      loadBgProg = makeProg("loadbg", VS, FS, "", false, false);
    }
    const float srcAsp = (float)LOAD_PREVIEW_W / (float)LOAD_PREVIEW_H;
    const float dstAsp = (float)pw / (float)std::max(1, ph);
    float sx = dstAsp > srcAsp ? 1.0f : dstAsp / srcAsp;
    float sy = dstAsp > srcAsp ? srcAsp / dstAsp : 1.0f;
    glBindFramebuffer(GL_FRAMEBUFFER, fb);
    glViewport(0, 0, pw, ph);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    loadBgProg.use();
    loadBgProg.f("uK", k);
    loadBgProg.v2("uScale", sx, sy);
    Renderer::tex(TU_A, GL_TEXTURE_2D, loadBgTex);
    loadBgProg.i("uBg", TU_A);
    glBindVertexArray(loadBgVao);
    glDrawArrays(GL_TRIANGLES, 0, 3);
  }

  // The picture that stands while the city is being put up; k: how much of it is done. The name is where the title will have it.
  void loading(float k, GLuint fb, int pw, int ph) {
    drawLoadingBg(k, fb, pw, ph);
    Renderer::tex(TU_NOISE, GL_TEXTURE_2D, R.noise);
    ink.begin(fb, pw, ph);
    const float z = std::min(142.f, ink.W * .105f);
    // Scrim gradients matching the title screen so the logo and progress bar stay crisp over the blurred skyline.
    ink.side(0, 0, ink.W * .60f, ink.H, C(Ink::NIGHT, .56f), C(Ink::NIGHT, 0));
    ink.grad(0, ink.H - 180, ink.W, 180, C(Ink::NIGHT, 0), C(0x0d0c11, .82f));
    ink.box(0, ink.H - 86, ink.W, 86, 0, C(0x0d0c11, .78f));
    logo(66, 152, z, 1);
    Hud::Fx f = Hud::ol(2);
    f.track = .06f;
    ink.text(FN_CAPS, 19, 70, ink.H - 112, C(Ink::PAPER),
             k < .55f   ? "MIXING PAINT"
             : k < .76f ? "POURING ASPHALT"
             : k < .92f ? "WAXING CARS"
                        : "WAKING EVERYBODY UP",
             -1, f);
    const int n = 24;
    const float w = (ink.W - 140) / n;
    for (int i = 0; i < n; i++) {
      const float a = sat(k * n - i);
      ink.box(70 + i * w, ink.H - 50, w * .56f, 14, 2, C(Ink::CAB, .16f + .84f * a));
    }
    ink.flush();  // the dashes of a road
  }

  // ---- everything flat, once per frame ----
  void paint(bool play, bool tape, const Snap &s, const View &v, float dt, GLuint fb, int pw, int ph) {
    ink.begin(fb, pw, ph);
    if (play) {
      ui.begin(pw, ph);
      player.sight(v);
      ui.flush(fb, pw, ph);
      const bool reserveComp = compass3d && (gDash.goalOn || gDash.pinOn) && !(hero.dead || hero.busted) && !missions.talking() && !places.homeTour();
      hud.live(sk8, s, v, dt, reserveComp);
      hud.take(20, ink.H - 206, 184, 206);
      const float liveA = (hero.dead || hero.busted ? sat(1 - hero.deadT * 2.5f) : 1.f) * (1 - hud.sceneA);
      Ink::Dim d(ink, liveA);
      chart.radar(s, v, dt, 28 + 84, ink.H - 28 - 84, 84, ink.dim);
      const float compTop = std::max(hud.topEndY, (showFps && fpsNow > .5f) ? (gTouchOsdAlpha > .25f ? 90.f : 46.f) : (gTouchOsdAlpha > .25f ? 58.f : 14.f));
      gCompass3D.draw(s, v, dt, compTop, liveA * (1 - hud.helpA), compass3d);
    }
    if (play && places.dark() > 0) ink.box(0, 0, ink.W, ink.H, 0, Ink::C(0x000000, places.dark()));
    if (play && missions.roll > 5 && !missions.talking()) credits(missions.roll - 5);
    if (play) {
      saves.mark();
      if (places.tuneOpen) hud.tuningBay(dt);
      hud.ending();
    }
    if (tape) hud.tape(replay, dt);
    if (!play && !tape) draw(s, dt);
    if (gDrawTouchOsd) gDrawTouchOsd(dt);
    if (showFps && fpsNow > .5f) {
      std::string txt = fmt("%3.0f FPS  %4.1fms", fpsNow, frameMsNow);
      if (R.scale < .99f) txt += fmt("  %.0f%%", R.scale * 100.f);
      const float w = ink.width(FN_TAPE, 15, txt) + 22, x = (ink.W - w) * .5f, y = gTouchOsdAlpha > .25f ? 58.f : 14.f;
      unsigned col = fpsNow >= 55 ? Ink::GO : fpsNow >= 36 ? Ink::CAB : Ink::STOP;
      ink.plate(x, y, w, 28, .78f, 7);
      ink.text(FN_TAPE, 15, x + w * .5f, y + 14.5f, C(col), txt, 0, Hud::ol(1.6f));
    }
    ink.flush();
  }
};
static Front front;
// ---- between the running game and the file ------------------------------------
// take() reads everything SaveData knows out of the modules, apply() puts it back: he stands outside home, healthy and unknown to the police, and the phone is
// about to ring. What a job was in the middle of is not kept.
void Saves::keep(SaveData &d) const {
  d.music = snd.music;
  d.shake = front.shake;
  d.invert = front.invert;
  d.gain = front.gain;
  d.sky = front.sky;
  d.showFps = front.showFps;
  d.fpsLimit = front.fpsLimit;
  d.compass3d = front.compass3d;
  d.mute = ears.mute;
  d.view[0] = cam.mode;
  d.view[1] = mcam.mode;
}
void Saves::options() const {
  const SaveData &d = held;
  snd.music = d.music;
  front.shake = d.shake;
  front.invert = d.invert;
  front.gain = d.gain;
  front.sky = d.sky;
  front.showFps = d.showFps;
  front.fpsLimit = d.fpsLimit;
  front.compass3d = d.compass3d;
  ears.mute = d.mute;
  cam.mode = d.view[0];
  mcam.mode = d.view[1];
  front.startHour = d.hour;
  hud.seeded = false;
}
void Saves::anew() {
  player.look = skaterLook();
  places.seenTapes = places.seenSecretTapes = 0;
  freeroam.seenBoards = 0;
  if (front.startHour == held.hour) front.startHour = SaveData().hour;
  start(false);
}
std::array<long, 12> Saves::marks() const {
  long w = 0, times = 0;
  for (float q : missions.flightBest) times += (long)(q * 100);
  for (int k : missions.wanted) w |= 1L << k;
  return {(long)missions.done,
          missions.bought,
          (long)missions.owns.size(),
          (long)missions.beaten,
          (long)missions.raced,
          (long)(missions.best * 100),
          w,
          places.tapes + places.secretTapes * 1000L,
          places.jumps + freeroam.totalSpeedStars() * 1000L + freeroam.boardsSmashed * 100000L,
          places.spent,
          (long)(missions.flights | (uint64_t)missions.flightGold << 32),
          times};
}
SaveData Saves::take() const {
  SaveData d;
  keep(d);
  const Missions &M = missions;
  const Tally &q = front.tally;
  d.jobs = M.done;
  d.outfit = player.look.outfit;
  d.cash = hero.cash;
  d.weapon = hero.weapon;
  d.armor = hero.armor;
  d.guns = 0;
  for (int i = 0; i < WP_N; i++) {
    d.guns |= (uint64_t)hero.has[i] << i;
    d.ammo[i] = hero.ammo[i];
  }
  d.rides = M.owns;
  d.pick = (int)M.pick;
  d.bought = M.bought;
  d.gone = M.giftGone;
  d.asked = M.pitched;
  for (int k : M.wanted) d.list |= 1ull << k;
  d.races = M.raced;
  d.spots = M.beaten;
  d.flights = M.flights;
  d.flightGold = M.flightGold;
  std::copy(M.flightBest, M.flightBest + 32, d.flightBest);
  d.airJobs = M.airJobs;
  d.lap = M.best;
  for (int i = 0; i < TAPE_N; i++) d.tapes |= (uint64_t)places.tape[i] << i;
  d.secretTapes = 0;
  for (int i = 0; i < SECRET_TAPE_N; i++) d.secretTapes |= (uint64_t)places.secretTape[i] << i;
  d.secretTape = places.secretTape[0];
  for (int i = 0; i < JUMP_N; i++) d.jumps |= (uint64_t)places.jump[i] << i;
  d.score = sk8.score;
  d.combo = sk8.best;
  d.skated = sk8.spots;
  d.hour = replay.on && hour >= 0 ? hour : gEnv.hour;
  d.secs = q.secs;
  std::copy(q.way, q.way + 4, d.way);
  d.earned = q.earned;
  d.deeds = places.deeds;
  d.lastHome = places.lastHome;
  d.spent = places.spent;
  d.damage = q.damage;
  d.stolen = q.stolen;
  d.crashes = q.crashes;
  d.wrecks = q.wrecks;
  d.demolished = q.demolished;
  d.busts = q.busts;
  d.wipes = q.wipes;
  d.air = q.air;
  d.top = q.top;
  for (int i = 0; i < Hud::L_N; i++) {
    d.known |= (uint64_t)hud.book[i].done << i;
    d.told[i] = hud.book[i].told;
  }
  d.coach[0] = hud.hint;
  d.coach[1] = (int)hud.did;
  d.coach[2] = (int)std::min(99.f, hud.prompts);
  d.pinned = gDash.pinOn;
  d.pin[0] = gDash.pin.x;
  d.pin[1] = gDash.pin.z;
  for (int i = 0; i < SPEED_TRAP_N; i++) {
    d.speedStars[i] = freeroam.speedStars[i];
    d.speedBest[i] = freeroam.speedBest[i];
  }
  d.boards = freeroam.boardsMask;
  d.seenTapes = places.seenTapes;
  d.seenSecretTapes = places.seenSecretTapes;
  d.seenBoards = freeroam.seenBoards;
  for (int i = 0; i < 32; i++) d.rideMods[i] = i < (int)M.ownMods.size() ? (int)M.ownMods[i] : 0;
  d.mend();
  return d;
}
void Saves::apply(const SaveData &d) {
  Missions &M = missions;
  if (hero.mode == PM_ENTER) player.stopEnter();
  if (hero.veh >= 0) {
    cars.v[hero.veh].driver = DR_NONE;
    cars.v[hero.veh].in = VehCtl();
  }
  M.clean();
  M.cur = -1;
  M.story = M.rerun = M.face = M.fresh = M.enter = false;
  M.after = nullptr;
  M.failed = M.againCourse = M.save.m = -1;
  M.failT = M.restT = 0;
  M.call.clear();
  M.callT = 2.5f;
  M.awake = 0;
  M.roll = -1;
  M.dawn = 24;
  for (auto &a : M.act) a.on = false;
  for (auto &a : M.host) a.on = false;
  M.race = Race();
  M.done = M.told = (uint32_t)d.jobs;
  M.bought = d.bought;
  M.pitched = d.asked;
  M.raced = (uint32_t)d.races;
  M.beaten = (uint32_t)d.spots;
  player.look = skaterLook(d.outfit);
  M.flights = (uint32_t)d.flights;
  M.flightGold = (uint32_t)d.flightGold;
  std::copy(d.flightBest, d.flightBest + 32, M.flightBest);
  M.lastFlight = M.desk = -1;
  M.airJobs = d.airJobs;
  M.best = d.lap;
  M.wanted.clear();
  for (auto &q : LIST)
    if (d.list >> q.kind & 1) M.wanted.push_back(q.kind);
  if (M.gift.i >= 0 && cars.v[M.gift.i].on && cars.v[M.gift.i].gen == M.gift.gen) cars.remove(M.gift.i);
  M.gift = Missions::Slot();
  if (M.delivered.i >= 0 && cars.v[M.delivered.i].on && cars.v[M.delivered.i].gen == M.delivered.gen) cars.remove(M.delivered.i);
  M.delivered = Missions::Slot();
  M.owns = d.rides;
  M.ownMods.assign(d.rides.size(), 0);
  for (size_t i = 0; i < d.rides.size() && i < 32; i++) M.ownMods[i] = (uint16_t)d.rideMods[i];
  M.pick = d.rides.empty() ? 0 : (size_t)d.pick;
  M.garage = d.rides.empty() ? (int)VK_SPORT : d.rides[M.pick].first;
  M.garageCol = d.rides.empty() ? 0xd8201a : d.rides[M.pick].second;
  M.garageMod = d.rides.empty() ? (uint16_t)0 : M.ownMods[M.pick];
  M.giftGone = d.gone && d.rides.empty();
  freeroam.resetProgress();
  for (int i = 0; i < SPEED_TRAP_N; i++) {
    freeroam.speedStars[i] = d.speedStars[i];
    freeroam.speedBest[i] = d.speedBest[i];
  }
  const uint64_t boardValidMask = SMASH_BOARD_N >= 64 ? ~0ull : ((1ull << SMASH_BOARD_N) - 1ull);
  freeroam.boardsMask = d.boards & boardValidMask;
  freeroam.boardsSmashed = __builtin_popcountll(freeroam.boardsMask);
  freeroam.seenBoards = (d.seenBoards | freeroam.boardsMask) & boardValidMask;
  places.tapes = places.jumps = places.rage = 0;
  for (int i = 0; i < TAPE_N; i++) places.tapes += places.tape[i] = d.tapes >> i & 1;
  places.secretTapes = 0;
  for (int i = 0; i < SECRET_TAPE_N; i++) places.secretTapes += places.secretTape[i] = (d.secretTapes >> i & 1) || (i == 0 && d.secretTape);
  places.seenTapes = d.seenTapes | d.tapes;
  places.seenSecretTapes = d.seenSecretTapes | d.secretTapes;
  for (int i = 0; i < JUMP_N; i++) places.jumps += places.jump[i] = d.jumps >> i & 1;
  for (float &b : places.back) b = 0;
  places.coins.clear();
  places.spray = -1;
  places.resetJump();
  places.tuneOpen = false;
  places.tuneBooth = -1;
  places.tuneSel = 0;
  places.tuneMsg.clear();
  places.tuneMsgT = 0;
  places.dipT = -1;
  places.dipDo = nullptr;
  places.freebie = false;
  places.rageT = 0;
  places.rageSum = 0;
  places.deeds = d.deeds;
  places.lastHome = d.lastHome;
  places.offer = -1;
  places.spent = d.spent;
  gDestruct.pendingDamage = 0;
  gDestruct.pendingBuildings = 0;
  police.clear();
  hero.dead = hero.busted = false;
  hero.deadT = hero.heat = hero.aim = 0;
  hero.hp = hero.stamina = 1;
  hero.cash = d.cash;
  hero.armor = d.armor;
  hero.weapon = d.weapon;
  for (int i = 0; i < WP_N; i++) {
    hero.has[i] = d.guns >> i & 1;
    hero.ammo[i] = d.ammo[i];
  }
  sk8.cb = Combo();
  sk8.score = d.score;
  sk8.best = d.combo;
  sk8.spots = d.skated;
  sk8.recent.clear();
  gEnv.hour = d.hour;
  Tally &q = front.tally;
  q = Tally();
  q.secs = d.secs;
  std::copy(d.way, d.way + 4, q.way);
  q.earned = d.earned;
  q.cashWas = d.cash;
  q.damage = d.damage;
  q.stolen = d.stolen;
  q.crashes = d.crashes;
  q.wrecks = d.wrecks;
  q.demolished = d.demolished;
  q.busts = d.busts;
  q.wipes = d.wipes;
  q.air = d.air;
  q.top = d.top;
  gDash.big.clear();
  gDash.line.clear();
  gDash.bigT = gDash.lineT = gDash.tipT = 0;
  gDash.pinOn = d.pinned;
  gDash.pin = {d.pin[0], 0, d.pin[1]};
  for (int i = 0; i < Hud::L_N; i++) {
    hud.book[i].done = d.known >> i & 1;
    hud.book[i].told = d.told[i];
    hud.book[i].at = -999;
  }
  hud.lesson = -1;
  hud.hint = d.coach[0];
  hud.did = (unsigned)d.coach[1];
  hud.prompts = d.coach[2];
  hud.hintT = hud.hintDone = 0;
  hud.cash = hud.cashFrom = (double)d.cash;
  hud.gain = 0;
  hud.shown = (double)d.score;
  hud.weapWas = d.weapon;
  hud.starsWas = 0;
  hud.seeded = false;
  const auto &home = HOMES[places.lastHome];
  const vec3 p = home.arrival();
  W.stream(p, {0, 0, 0}, true);
  player.fadeT = 0;
  player.toFoot(Player::freeNear(onLand(p), p.y + .5f), places.lastHome ? home.yaw : 0.f);
  player.board = true;
  mcam.yaw = cam.yaw = hero.yaw;
}
