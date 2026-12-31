// ============================================================================
//  10. COMPUTER DRIVERS
//      Anyone chasing, fleeing or racing in a VM_SIM vehicle has a Pilot, which
//      works the same pedals as the player. Ordinary traffic runs on rails.
// ============================================================================

bool tileReady(vec3 p);
bool unseen(vec3 p, float near = 45);

// The road network for people who ignore one-way signs: every stretch can be driven both ways. A leg is 2 * road + direction, 0 along the points of the road
// and 1 against them.
struct Streets {
  struct Way {
    std::vector<vec3> p;
    std::vector<float> d;
    float hw, spd, len;
    int n0, n1;
    bool law[2], split;
  };
  std::vector<Way> way;
  std::vector<std::vector<int>> out;
  std::vector<float> best;
  std::vector<int> from;  // law: which directions are legal; split: a median runs down the middle
  void init();
  vec3 at(int leg, float s, vec3 *dir = nullptr) const;
  int end(int leg) const { return leg & 1 ? way[leg >> 1].n0 : way[leg >> 1].n1; }
  int nearest(vec3 p, float &s) const;
  bool find(vec3 a, vec3 head, vec3 b, std::vector<int> &leg, float &s0, float &s1, float turn = 4.5f);
  int tail = 0;
};
SHARED Streets streets;

static float pilotRisk(int slot, vec3 &p,
                       vec3 &v);  // in the police module: person number slot for drivers to watch out for; returns his radius, 0 when there is nobody

struct Pilot {
  enum Way {
    GO,
    RAM,
    BESIDE,
    AHEAD,
    BEHIND
  };  // what to do with the goal when it is near: stop there, run into it, keep level with it, get in front of it and slow it down, or sit on its tail
  static constexpr float H = 4;  // metres between points of the path
  std::vector<vec3> path;
  size_t at = 0;
  float again = 0, stuck = 0, back = 0;
  void reset() {
    *this = Pilot();
  }  // again: seconds until it may look for another way; stuck: seconds without getting anywhere; back: seconds of reversing left
  std::vector<float> lim, lo, hi;
  vec3 to, from;
  int way = GO, prey = -1, jams = 0, shape = 0;
  float side = 1, off = 0, frac = 0, hold = 99, think = 0, swerve = 0, vt = 0, stop = 1e9f, gone = 0, wall = 0;
  bool direct = false, warp = true, arrived = false, shut = false;
  vec3 fork;
  uint32_t gen =
      0;  // lim: speed each point can be taken at; lo, hi: room to the left (negative) and right of it. prey: vehicle being hunted, never dodged. side: which
          // side of it to keep, +1 its right. off: how far it swerves off its line now. hold: speed allowed by what is in front. stop: distance to a red light.
          // shut: a wall or something parked is in the way, and wall: for how many seconds. warp: may reappear elsewhere when hopelessly stuck out of sight

  // ---- what the vehicle can do ----
  struct Can {
    float lat, brk, wb, half, wide;
    bool two;
  };
  static Can can(const Vehicle &c, bool rude);
  static float wheel(const Vehicle &c, float k);

  // ---- finding the way ----
  // Turns a rough line with room on both sides into points H apart that take the bends as wide as the room allows, and works out how fast each can be driven.
  struct Knot {
    vec3 p, n;
    float lo, hi, o;
  };
  void lay(std::vector<Knot> &k, const Can &q, float top, bool rude);
  void plan(const Vehicle &c, vec3 goal, float top, bool rude);

  // ---- watching the road ----
  struct Block {
    float s, lat, half, w;
    bool man;
  };  // s metres ahead something will be lat to the right of the line, half wide each way, going w m/s the same way
  vec3 line(const Vehicle &c, float s, vec3 &n) const;
  float walls(const Vehicle &c, const Can &q, float o, float e0, float D, float far) const;
  void look(const Vehicle &c, const Can &q, bool rude, float v);

  VehCtl drive(const Vehicle &c, vec3 goal, vec3 goalV, float top, bool rude, float dt);
  bool rescue(const Vehicle &c);
};
