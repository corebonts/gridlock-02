// A floor is a set of irregular bays, each carried by a column and four
// edge connections. Only the bays of structures that were hit exist in RAM.
namespace Fracture {
struct Bay {
  bool present = false, core = false;
  int span = 0;
  float roof = 0, mass = 0, load = 0, design = 0, damage = 0, deflection = 0, speed = 0;
  float joint[4] = {1, 1, 1, 1};
};
struct Structure {
  int tile = -1, key = -1, nx = 0, ny = 0, nz = 0, remaining = 0;
  bool landmark = false, collapsed = false;
  float touchedAt = 0, nextSolve = -1, strength = 1, lastEvent = -10;
  vec3 lo, hi, step;
  std::vector<Bay> bays;
  std::vector<FractureCut> cuts;
  int neighbor(int i, int edge) const;
  vec2 corner(int x, int y, int z) const;
  FractureCut volume(int i) const;
  void init(const Tile &t, const Solid &hit, const std::vector<Solid> &sol);
  void distribute(bool design);
  void detach(int i, vec3 kick, int &serial);
  bool solve(int &serial, float dt);
  void strike(vec3 p, vec3 out, float power, int &serial);
};

struct Pose {
  float t;
  vec3 p;
  quat q;
};
struct Piece {
  GpuMesh mesh;
  int id = -1, tile = -1, structure = -1;
  bool active = false, synthetic = false, falling = false;
  bool stays = false;  // lies where it came to rest, and is not swept up into a mound
  bool live() const { return active || falling; }
  float birth = 0, end = 1e9f, mass = 1, sleep = 0, hitTime = -1;
  vec3 p, v, w, h, invI;
  quat q;
  std::vector<Pose> track;
  void sample(float time) {
    if (track.empty() || time - track.back().t >= .031f) track.push_back({time, p, q});
  }
  Pose at(float t) const {
    auto it = std::lower_bound(track.begin(), track.end(), t, [](const Pose &a, float b) { return a.t < b; });
    if (it == track.end()) return track.back();
    if (it == track.begin()) return *it;
    const auto &a = it[-1];
    float u = sat((t - a.t) / (it->t - a.t));
    return {t, lerp(a.p, it->p, u), qlerp(a.q, it->q, u)};
  }
  vec3 inertia(vec3 t) const { return qrot(q, invI * qrot(qconj(q), t)); }
  vec3 velocity(vec3 offset) const { return v + cross(w, offset); }
  void impulse(vec3 off, vec3 j) {
    v += j / mass;
    w += inertia(cross(off, j));
    if (len(w) > 9) w = norm(w) * 9;
  }
  float compliance(vec3 offset, vec3 n) const {
    vec3 arm = cross(offset, n);
    return 1 / mass + dot(arm, inertia(arm));
  }
  float contact(vec3 point, vec3 n, float penetration, Piece *other = nullptr) {
    vec3 a = point - p, b = other ? point - other->p : vec3{};
    vec3 rel = velocity(a) - (other ? other->velocity(b) : vec3{});
    float speed = -dot(rel, n);
    float share = other ? other->mass / (mass + other->mass) : 1;
    p += n * (penetration * share);
    if (other) other->p -= n * (penetration * (1 - share));
    if (speed <= 0) return 0;
    float j = 1.12f * speed / (compliance(a, n) + (other ? other->compliance(b, n) : 0));
    vec3 tan = rel + n * speed;
    vec3 impulseN = n * j - tan * std::min(j * .54f / std::max(.01f, len(tan)), mass * share * .26f);
    impulse(a, impulseN);
    if (other) other->impulse(b, -impulseN);
    return j;
  }
  vec3 closest(vec3 x) const {
    vec3 l = qrot(qconj(q), x - p);
    return p + qrot(q, {clampf(l.x, -h.x, h.x), clampf(l.y, -h.y, h.y), clampf(l.z, -h.z, h.z)});
  }
  // The slab carries its adjoining column/beam ends through a yielding
  // ball joint. Solve three effective-mass constraints at the shared anchor.
  bool connected = false;
  vec3 anchorA, anchorB;
  float strain = 0;
  void join(Piece &parent) {
    vec3 anchor = (closest(parent.p) + parent.closest(p)) * .5f;
    anchorA = anchor - p;
    anchorB = anchor - parent.p;
    connected = true;
  }
  void joint(Piece &parent, float dt) {
    if (!parent.active || !active) {
      connected = false;
      return;
    }
    vec3 a = qrot(q, anchorA), b = qrot(parent.q, anchorB), error = p + a - parent.p - b;
    if (len(error) > .48f) {
      connected = false;
      return;
    }
    for (vec3 axis : {vec3{1, 0, 0}, vec3{0, 1, 0}, vec3{0, 0, 1}}) {
      vec3 rel = velocity(a) - parent.velocity(b);
      float lambda = -dot(rel + error * (.15f / dt), axis) / (compliance(a, axis) + parent.compliance(b, axis));
      strain += fabsf(lambda) / std::min(mass, parent.mass);
      if (strain > 3.5f) {
        connected = false;
        return;
      }
      impulse(a, axis * lambda);
      parent.impulse(b, -axis * lambda);
    }
    strain *= .97f;
  }
  // Separating axes of two oriented boxes, including edge/edge contacts.
  void pair(Piece &b) {
    vec3 d = p - b.p;
    float reach = len(h) + len(b.h);
    if (dot(d, d) > reach * reach) return;
    vec3 aX = qrot(q, {1, 0, 0}), aY = qrot(q, {0, 1, 0}), aZ = cross(aX, aY);
    vec3 bX = qrot(b.q, {1, 0, 0}), bY = qrot(b.q, {0, 1, 0}), bZ = cross(bX, bY);
    vec3 normal{};
    float overlap = 1e6f;
    auto test = [&](vec3 axis) {
      float l = len(axis);
      if (l < .001f) return true;
      axis = axis / l;
      float depth = fabsf(dot(aX, axis)) * h.x + fabsf(dot(aY, axis)) * h.y + fabsf(dot(aZ, axis)) * h.z + fabsf(dot(bX, axis)) * b.h.x +
                    fabsf(dot(bY, axis)) * b.h.y + fabsf(dot(bZ, axis)) * b.h.z - fabsf(dot(d, axis));
      if (depth < overlap) {
        normal = axis * sgn(dot(d, axis));
        overlap = depth;
      }
      return depth > 0;
    };
    for (vec3 axis : {aX, aY, aZ, bX, bY, bZ})
      if (!test(axis)) return;
    for (vec3 a : {aX, aY, aZ})
      for (vec3 z : {bX, bY, bZ})
        if (!test(cross(a, z))) return;
    contact((closest(b.p) + b.closest(p)) * .5f, normal, overlap * .62f, &b);
  }
};
} // namespace Fracture
