// ============================================================================
//  THE BENCHMARK (build.sh --bench, tools/benchmark.py)
//     Shows the same scenes at the same size in the same order, and writes down where the time went (core/profile.h). Only in a benchmark build.
//     The clock of the game goes on by exactly 1/60 s a picture, however long that takes, the weather and the hour stand still, and the resolution is
//     fixed. Crowds and traffic are close to the same every time but not exactly: compare several runs.
//     A new scene is a row of SCENES.
// ============================================================================
namespace Bench {
struct Scene {
  const char *name;
  float hour, rain;
  int frames;            // measured, after WARM that are not
  void (*set)();         // puts everybody in place
  void (*step)(int f);   // before every picture, f from -WARM. May be null
  View (*view)(int f);   // null: the camera of the game
};
static const int SETTLE = 900, WARM = 60;  // SETTLE: ticks before the first picture, in which the streets fill and the cars spread out

static vec3 at;         // where he stands
static float facing = 0;
static void stand(vec3 p, float yaw) {
  at = p;
  facing = yaw;
  W.stream(p, {}, true);
  hero.p = p;
  metroTrains.place();
  player.toFoot(p, yaw);
  mcam = ModeCam();
  mcam.yaw = cam.yaw = yaw;
}
static void lookAbout(int f) { mcam.yaw = cam.yaw = facing + .5f * sinf(f * .013f); }

// The first train comes in at a stop `secs` from now, the others follow in their places.
static void trainDue(const char *stop, float secs) {
  const Metro::Run &r = metroTrains.run[0];
  float t = 0;
  for (size_t i = 0; i < r.leg.size() && strcmp(metro::map().stop[r.stop[i]].def->name, stop); i++) t += r.dwell(i) + r.leg[i];
  const int n = (int)metroTrains.train.size();
  for (int k = 0; k < n; k++) {
    Metro::Train &q = metroTrains.train[k];
    if (q.run) continue;
    q.t = fmodf(t - secs + r.round * (1 + k / (float)n), r.round);
    q.door[0] = q.door[1] = 0;
    q.now = r.at(q.t);
    for (int c = 0; c < TrainPlan::CARS; c++) q.car[c] = Metro::pose(r.line, q.now.side, q.now.s, c);
  }
}
static const metro::Stop &station(const char *name) {
  for (const metro::Stop &s : metro::map().stop)
    if (!strcmp(s.def->name, name)) return s;
  return metro::map().stop[0];
}
// On the pavement behind an open flight of stairs of 50 St, looking down it.
static void besideStairs() {
  const metro::Stop &s = station("50 St");
  const metro::WayDef *best = nullptr;
  for (size_t i = 0; i < metro::wayDefs().size(); i++) {
    const metro::WayDef &w = metro::wayDefs()[i];
    if (w.line != s.def->line || w.kind == metro::WAY_HOUSE || w.kind == metro::WAY_HATCH || !metro::map().wayBuilt[i]) continue;
    if (!best || fabsf(w.s - s.s) < fabsf(best->s - s.s)) best = &w;
  }
  if (!best) return;
  const vec3 a = metro::map().world(best->line, best->s - best->down * 2.5f, best->o, CURB), b = metro::map().world(best->line, best->s + best->down * 2.f, best->o, CURB);
  stand(a, atan2f(b.z - a.z, b.x - a.x));
}

static const float DRIVE_X = avX(3) - 2, DRIVE_Z = -820, DRIVE_V = 28;
static void drive(int f) {
  if (hero.veh < 0) return;
  Vehicle &c = cars.v[hero.veh];
  const float z = DRIVE_Z + DRIVE_V * std::max(0, f + WARM) / 60;
  for (int i = 0; i < VEH_MAX; i++) {  // a free lane
    const Vehicle &o = cars.v[i];
    if (o.on && i != hero.veh && fabsf(o.p.x - DRIVE_X) < 3 && o.p.z > z - 6 && o.p.z < z + 45) cars.remove(i);
  }
  c.p = {DRIVE_X, c.p.y, z};
  c.q = qaxis({0, 1, 0}, -PI / 2);
  c.v = {0, 0, DRIVE_V};
  c.w = {0, 0, 0};
  mcam.yaw = cam.yaw = PI / 2;
}

static std::vector<int> ring;
static void crash(int f) {
  const int k = (f + WARM) % 180;
  const vec3 mid{avX(3), 0, -262};
  if (k == 0) {
    for (int i : ring) cars.remove(i);
    ring.clear();
    static const int kinds[] = {VK_CAB, VK_SEDAN, VK_VAN, VK_SPORT};
    for (int i = 0; i < 10; i++) {
      const float a = TAU * i / 10;
      const int id = cars.spawn(kinds[i % 4], mid + vec3{cosf(a) * 5.5f, .1f, sinf(a) * 9}, a, VM_SIM);
      if (id < 0) continue;
      cars.v[id].v = vec3{-cosf(a), 0, -sinf(a)} * 14.f;
      ring.push_back(id);
    }
  }
  if (k == 40 || k == 70 || k == 100) blasts.detonate(mid + vec3{(k - 70) * .1f, .5f, (k - 70) * .2f}, 1.5f, -1, DR_NONE);
}

static const Scene SCENES[] = {
    {"street", 14, 0, 480, [] { stand({avX(3) + 10.5f, CURB, -50}, -PI / 2); }, lookAbout, nullptr},
    {"times square", 14, 0, 480, [] { stand({bwayX(112) + 9.3f, CURB, 112}, -PI / 2 - .25f); }, lookAbout, nullptr},
    {"times square night", 22, 0, 480, [] { stand({bwayX(112) + 9.3f, CURB, 112}, -PI / 2 - .25f); }, lookAbout, nullptr},
    {"times square rain", 22, 1, 480, [] { stand({bwayX(112) + 9.3f, CURB, 112}, -PI / 2 - .25f); }, lookAbout, nullptr},
    {"park", 11, 0, 480, [] { stand({600, .1f, -1060}, -PI / 2); }, lookAbout, nullptr},
    {"high", 17, 0, 480, [] { stand({bwayX(112) + 9.3f, CURB, 112}, -PI / 2); }, nullptr,
     [](int f) {
       View v;
       v.eye = {avX(5), 150, 330};
       const vec3 d = yawDir(-PI / 2 + .5f * sinf(f * .013f));
       v.at = v.eye + d * 100.f + vec3{0, -28, 0};
       return v;
     }},
    {"platform", 14, 0, 480,
     [] {
       const metro::Stop &s = station("50 St");
       trainDue("50 St", SETTLE * DT + .5f);
       const vec3 a = metro::map().world(s.def->line, s.s - 8, metro::BOX_EDGE + 2, metro::map().frame(s.def->line, s.s).p.y + metro::PLAT_H), b = metro::map().world(s.def->line, s.s, metro::BOX_EDGE + 2, 0);
       stand(a, atan2f(b.z - a.z, b.x - a.x));
     },
     lookAbout, nullptr},
    {"train", 14, 0, 480,
     [] {
       const Metro::Run &r = metroTrains.run[0];
       trainDue(metro::map().stop[r.stop[0]].def->name, -r.dwell(0) - 1);
       const CarPose &c = metroTrains.train[0].car[1];
       stand(c.world({TrainPlan::DOOR_X[1], TrainPlan::FLOOR, 0}), c.yaw);
     },
     nullptr, nullptr},
    {"stairs", 14, 0, 480, besideStairs, lookAbout, nullptr},
    {"drive", 15, 0, 840,
     [] {
       stand({DRIVE_X, 0, DRIVE_Z}, PI / 2);
       const int i = cars.spawn(VK_SPORT, {DRIVE_X, .1f, DRIVE_Z}, PI / 2, VM_SIM);
       if (i < 0) return;
       cars.v[i].driver = DR_PLAYER;
       hero.veh = i;
       hero.mode = PM_CAR;
     },
     drive, nullptr},
    {"crash", 14, 0, 540, [] { stand({avX(3) + 10.5f, CURB, -236}, -PI * .62f); }, crash, nullptr},
    {"golf", 11, 0, 480, [] { stand({-2620, terrainY(-2620, -1010), -1010}, -2.3f); }, lookAbout, nullptr},  // over the lake
};

static std::string only;      // names with commas between, empty: all
static int length = 0;        // measured pictures of each scene, 0: as in the table
static std::string path;      // of the results
static std::function<void(const char *)> shown;  // after the last picture of a scene, which is still there to be read

static void hold(const Scene &q) {
  gEnv.hour = q.hour;
  gEnv.rate = 0;
  gEnv.rain = gEnv.wet = q.rain;
  gEnv.fog = 0;
  hero.hp = 1;
  hero.heat = 0;
  hero.dead = hero.busted = false;
  R.scale = 1;
  R.lite = false;
  R.forceLite = false;
}
static void begin(const Scene &q) {
  game.mode = Game::PLAY;
  game.in = Input();
  front.title = false;
  gStory = false;
  if (hero.veh >= 0) cars.remove(hero.veh);
  hero.veh = -1;
  hold(q);
  q.set();
  for (int i = 0; i < SETTLE; i++) {
    hold(q);
    if (q.step == drive) drive(-WARM);
    game.tick(false);
    if (i % 60 == 0) W.stream(hero.p, {}, true);
  }
  W.stream(hero.p, {}, true);
}
// One picture. False when all scenes are done.
static bool frame(GLuint fb, int pw, int ph, float scale) {
  static int k = -1, f = 0;
  static double last = 0;
  const int N = (int)(sizeof SCENES / sizeof *SCENES);
  if (k < 0 || f >= (length ? length : SCENES[k].frames)) {
    if (k >= 0) {
      const std::string r = Profile::report(SCENES[k].name);
      if (FILE *o = fopen(path.c_str(), "a")) {
        fputs(r.c_str(), o);
        fclose(o);
      }
      if (shown) shown(SCENES[k].name);
    } else {
      if (path.empty()) path = gAndroidSaveDir + "/bench.tsv";
#ifdef GRIDLOCK_TUNE
      Tuning::dir = gAndroidSaveDir;
      Tuning::poll();
#endif
      if (FILE *o = fopen((gAndroidSaveDir + "/bench.txt").c_str(), "r")) {  // which scenes, for a phone, which has no command line
        char s[256];
        if (only.empty() && fgets(s, sizeof s, o)) only.assign(s, strcspn(s, "\r\n"));
        fclose(o);
      }
      if (FILE *o = fopen(path.c_str(), "w")) {
        fprintf(o, "#\t%dx%d\t%s\n", (int)(pw * scale), (int)(ph * scale), (const char *)glGetString(GL_RENDERER));
        fclose(o);
      }
    }
    do k++;
    while (k < N && !only.empty() && ("," + only + ",").find("," + std::string(SCENES[k].name) + ",") == std::string::npos);
    if (k >= N) {
      if (FILE *o = fopen(path.c_str(), "a")) {
        fputs("# done\n", o);
        fclose(o);
      }
      __android_log_print(ANDROID_LOG_INFO, "Gridlock02", "BENCH done");
      return false;
    }
    __android_log_print(ANDROID_LOG_INFO, "Gridlock02", "BENCH %s", SCENES[k].name);
    begin(SCENES[k]);
    f = -WARM;
    last = 0;
  }
  const Scene &q = SCENES[k];
  if (f == 0) Profile::record();
  const double now = Profile::now();
  Profile::frameBegin();
  if (last > 0) Profile::slot("cpu", "picture to picture").sum = now - last;
  last = now;
  {
    PROFILE("whole");
    hold(q);
    if (q.step) q.step(f);
    View v = game.advance(1.f / 60, true);
    if (q.view) v = q.view(f);
    hold(q);  // the weather moves by itself
    {
      PROFILE("ears");
      game.mix();
    }
    game.draw(v, 1.f / 60, fb, pw, ph, scale);
  }
  Profile::frameEnd();
  f++;
  return true;
}
}  // namespace Bench
