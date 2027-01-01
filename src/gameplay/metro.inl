// ============================================================================
//  THE TRAINS
//     They run by a timetable on the lines of metro::map(), which is the only place with coordinates. A stretch of builtDefs() with two open stations or
//     more gets its trains by itself: in a box they go round, down one track and back on the other, in tubes each track has its shuttle.
//     Nobody steers a train, so it is not a Vehicle: its place follows from its own clock, which stands still while somebody blocks a door.
//     Whoever is inside is moved along with the car before anything else happens in a tick. Walking, skating and falling then work as on solid ground, and all
//     speeds are measured against the floor of the car.
// ============================================================================
// The measures of a car, for the picture and for what is solid. x: along it, towards the cab. y: above the rails. z: to its right.
struct TrainPlan {
  static constexpr int CARS = 4, DOORS = 4;
  static constexpr float HL = 9.f, HW = metro::CAR_HW, IW = 1.43f, FLOOR = metro::PLAT_H, CEIL = 3.28f, ROOF = 3.62f, BOGIE = 6.3f;
  static constexpr float DOOR_X[DOORS] = {-6.6f, -2.2f, 2.2f, 6.6f}, DOOR_HW = .65f, DOOR_TOP = FLOOR + 1.98f, SLIDE = .61f;
  static constexpr float CAB_X = 7.55f, CAB_Z = .46f;  // the cab takes the right front corner; beside it one can look out ahead
  static constexpr float SEAT_Y = FLOOR + .45f, SEAT_D = .5f, ARM_D = .74f;  // ARM_D: from the middle of a door to where the bench begins
  struct Bench {
    float x0, x1, side;
  };
  static const std::vector<Bench> &benches();
  static const std::vector<vec2> &poles();  // (x, z)
  // Where somebody can be in a car: seats (p: the top of the bench) and places to stand beside the poles.
  struct Spot {
    vec3 p;
    float yaw;
    bool seat;
  };
  static const std::vector<Spot> &spots();
};
// Where a car is: the middle of its floor plan at the height of the rails.
struct CarPose {
  vec3 p;
  float yaw = 0, c = 1, s = 0;
  vec3 local(vec3 w) const {
    const vec3 d = w - p;
    return {d.x * c + d.z * s, d.y, d.z * c - d.x * s};
  }
  vec3 world(vec3 l) const { return p + turn(l); }
  vec3 turn(vec3 l) const { return {l.x * c - l.z * s, l.y, l.x * s + l.z * c}; }
  // Inside the car, or standing on its floor.
  bool holds(vec3 w, float pad = 0) const {
    const vec3 l = local(w);
    return fabsf(l.x) < TrainPlan::HL + pad && fabsf(l.z) < TrainPlan::HW + pad && l.y > TrainPlan::FLOOR - .3f && l.y < TrainPlan::ROOF - .1f;
  }
};
// Everything that was fixed to a car at one moment and is fixed to it still at the next.
struct Carry {
  CarPose a, b;
  float turn = 0;
  Carry(const CarPose &from, const CarPose &to) : a(from), b(to), turn(wrapPi(to.yaw - from.yaw)) {}
  vec3 point(vec3 w) const { return b.world(a.local(w)); }
  vec3 dir(vec3 v) const {
    const float cs = cosf(turn), sn = sinf(turn);
    return {v.x * cs - v.z * sn, v.y, v.x * sn + v.z * cs};
  }
  quat spin(quat q) const { return qmul(qaxis({0, 1, 0}, -turn), q); }
};

struct Metro {
  static constexpr int CARS = TrainPlan::CARS;
  static constexpr float VMAX = 15.5f, ACC = 1.1f, DEC = 1.2f;      // metres and seconds
  static constexpr float DWELL = 17, DWELL_END = 24, CLOSE = 3.4f;  // at a station and where the train turns back; CLOSE: seconds before it leaves the doors begin to shut
  static constexpr float DOOR_T = 1.25f;                            // how long a door takes
  static constexpr float HEADWAY = 150;                             // at least this between two trains of a loop
  // There and back, on a track each or on the same one.
  struct Run {
    int line = 0, side = 0;        // side: of a shuttle, +1 on the right of the line, -1 on the left. 0: a loop
    std::vector<int> stop;         // in the order of s
    std::vector<float> leg;        // seconds from each stop to the next
    float round = 0;               // seconds for there and back
    static float ride(float d);    // seconds over d metres from stand to stand
    static void glide(float d, float t, float &x, float &v, float &a);
    struct At {
      float s = 0, v = 0, a = 0;   // along the line
      bool stands = false;
      float since = 0, left = 0;   // seconds since it came in, and until it leaves
      int here = -1, next = -1;    // stops
      int side = 1;                // as for pose(): the track it is bound to run on
      int leg = 0;                 // the how manieth stop of the round it stands at or has left last
      float togo = 0;              // on the way: seconds until it stands
    };
    At at(float t) const;
    float dwell(size_t i) const { return i == 0 || i + 1 == stop.size() ? DWELL_END : DWELL; }
  };
  struct Train {
    int run = 0, paint = 0;
    float t = 0;                   // its own clock on the run
    Run::At now;
    float door[2] = {0, 0};        // 0 shut, 1 open: on the left and on the right of the line
    float horn = 0;
    CarPose car[CARS];
  };
  std::vector<Run> run;
  std::vector<Train> train;
  bool ready = false;
  int aboard = -1, aboardCar = -1;  // where the player is
  float struck = 0;

  // side: +1 on the track where s grows, -1 on the other. Close to where the line ends a train may still be on the one it came by: metro::trackAt
  static CarPose pose(int line, int side, float s, int car);
  static int track(int line, const Run::At &a) { return metro::trackAt(line, a.side, a.s) > 0 ? 1 : -1; }
  int platform(const Train &t) const { return platformSide(run[t.run].line, track(run[t.run].line, t.now)); }  // index into door[]
  static CarPose pose(const TrainS &t, int car) { return pose(t.line, t.side, t.s, car); }
  // The side of the line on which the platform lies, as an index into door[].
  static int platformSide(int line, int side) { return (metro::lineDefs()[line].form == metro::TUBES ? -side : side) > 0; }
  // Which car of the trains in a picture somebody at p is in: 4 * slot + car, or -1.
  static int carAt(const Snap &s, vec3 p, CarPose *at = nullptr);

  vec3 speed() const {           // of the train the player is in
    if (aboard < 0) return {};
    const Train &t = train[aboard];
    return t.car[aboardCar].turn({aboardCar & 1 ? -t.now.v : t.now.v, 0, 0});
  }

  void init();
  void step(float dt);
  bool skip();                  // on to shortly before the next stop, with everybody who is aboard. False: it is nearly there, or stands
  void place();                 // puts what is solid where the trains are
  void show(const Snap &s);     // the same for a replay
  void write(Snap &s) const;
  void draw(const Snap &s, const View &v);

 private:
  // What is solid of a car, in full for the few that are near somebody and as one block for the others.
  struct Hull {
    int key = -1;
    std::vector<int> id;
    CarPose at;
    float door[2] = {-1, -1};
  };
  static constexpr int NEAR_N = 4;
  Hull full[NEAR_N], block[TRAIN_N * CARS];
  struct Want {
    int key;
    CarPose at;
    float door[2];
  };
  void solids(std::vector<Want> &cars, vec3 who);
  static void parts(std::vector<Solid> &out, const float door[2]);
  void set(Hull &h, const Want *w, bool whole);
  bool blocked(const Train &t) const;
  bool clear(const Train &t) const;  // nobody between it and the next stop, or standing there
  void carry(const Train &t, const CarPose *old);
  void strike(Train &t);
  vec3 doorNear(const Train &t, int side) const;
  void tell(const Train &t) const;
};
SHARED Metro metroTrains;
