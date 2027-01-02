// ============================================================================
//  WHO TAKES THE METRO
//     A fixed number of people for each side of each station goes round and round: waits in the hall, walks down, waits on the platform, boards, sits or
//     stands, gets off, walks up again and out through the turnstiles to the street, where he becomes one of the crowd; somebody else comes in for him. All of them are only a few numbers; those close to the player get a body, a puppet of Life, and lose it when he
//     is gone. So nobody appears out of nothing in front of him, and a full train far away costs next to nothing.
// ============================================================================
// The flights between the platform and the hall of a stop, on one side.
struct MetroFlight {
  float foot, top, out;  // out: +1 when one walks off the foot towards growing s
  float o, yFoot, yTop;
  float up, down, past;  // o of who goes up, of who comes down, and of who walks by beside it
  bool belt = false;     // an escalator: he stands, and it takes him along
};
inline std::vector<MetroFlight> flightsOf(int stop, int side) {
  std::vector<MetroFlight> v;
  const float e = (float)side;
  for (const metro::Space &q : metro::map().space)
    if (q.kind == metro::SP_STAIR && q.stop == stop && q.built && (q.o0 > 0) == (side > 0)) {
      const bool up = q.yb > q.ya;
      const float o = fabsf(q.o0 + q.o1) / 2;
      v.push_back({up ? q.s0 : q.s1, up ? q.s1 : q.s0, up ? -1.f : 1.f, e * o, std::min(q.ya, q.yb), std::max(q.ya, q.yb), e * (o + .35f), e * (o - .35f), e * (o + 1.42f)});
    } else if (q.kind == metro::SP_ESCALATOR && q.stop == stop && q.built) {  // for both sides
      const bool up = q.yb > q.ya;
      const float a = q.s0 + metro::BELT_END, b = q.s1 - metro::BELT_END, o = up ? metro::BELT_O : -metro::BELT_O;
      v.push_back({up ? a : b, up ? b : a, up ? -1.f : 1.f, 0, std::min(q.ya, q.yb), std::max(q.ya, q.yb), o, -o, e * 2.45f, true});
    }
  return v;
}
struct MetroPeople {
  static constexpr int SHOW = 30, PER_STOP = 16, PER_TRAIN = 24, CAR_MAX = 10;  // SHOW: bodies at once
  enum State : uint8_t { HALL, WALK, WAIT, TO_DOOR, GONE, ENTER, RIDE, LEAVE };
  struct Rider {
    Look look;
    State st = HALL, then = HALL;  // then: what follows a walk
    int line = 0, stop = -1, side = 1;  // side: of the line, the sign of o; the train of that side stops there
    int train = -1, car = 0, spot = -1, door = 0, off = -1;
    vec3 at;        // along the line: (s, height, o). In a car (ENTER, RIDE, LEAVE): in the measures of the car
    vec3 wait;      // where he stands on the platform
    vec3 way[18];
    int wayN = 0, wayAt = 0;
    float yaw = 0;  // in the same frame as `at`
    float t = 0, sp = 0, pace = 1.3f, sit = 0, held = 0, fear = 0;
    int npc = -1, npcId = -1;
    bool out = false;     // on his way to the street
    bool astray = false;  // his body was thrown out of his way and walks back
    bool inCar() const { return st >= ENTER; }
  };
  std::vector<Rider> who;

  void init();
  void step(float dt);
  bool taken(int train, int car, int spot) const;
  int bodies() const;
  void scare(int train, int car);  // everybody in this car
  void forget();  // sends all bodies away

 private:
  Rng r{2002};
  float lookT = 0;
  vec3 place(const Rider &q, float *yaw = nullptr) const;  // in the world
  void toHall(Rider &q);
  void toPlatform(Rider &q);
  bool toStreet(Rider &q);
  void fromStreet(Rider &q);
  void gone(Rider &q);
  void between(Rider &q, vec3 a, vec3 b);
  void go(Rider &q, State st, State then) { q.st = st, q.then = then, q.wayAt = 0; }
  bool walk(Rider &q, float dt);
  bool board(Rider &q);
  void enter(Rider &q);
  void back(Rider &q);
  bool ashore(Rider &q);
  void aboard(Rider &q, float dt);
  void seated(Rider &q, int train, int car);  // is there from the start
  int freeSpot(int train, int car);
  void think(Rider &q, float dt);
  void bodiesNear();
  void wear(Rider &q, float dt);
};
SHARED MetroPeople metroPeople;
