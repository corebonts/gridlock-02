// ./tools/run_game_test.sh tools/test_people.cpp --dev
// People: every look at every level of detail gives a sound mesh, everybody keeps the clothes he always had, and what a full street costs.
#include "src/gridlock.cpp"
#define main gridlock_host_main
#include "linux/linux_main.cpp"
#undef main
#include <cassert>
#include <chrono>
#include <set>

static constexpr uint32_t CLOTHES = 0x2af91b1b;
// What a look wears, as it was before faces became individual. A change here means that people in the street, or the cast, were dressed anew.
static uint32_t clothes(const Look &l) {
  uint32_t h = 2166136261u;
  auto add = [&](int v) { h = (h ^ (uint32_t)v) * 16777619u; };
  for (int v : {l.hatT, l.topT, l.bag, l.shoeT, l.hold, l.wear, (int)l.longS, (int)l.fem, (int)l.skirt, (int)l.stripes, (int)l.open, (int)l.glasses, (int)l.phones, (int)l.capBack}) add(v);
  return h;
}

static void looks() {
  uint32_t h = 0;
  for (int i = 0; i < 400; i++) {
    Rng r(i * 7919 + 17), q(i * 31 + 5);
    h = h * 31 + clothes(randomLook(r));
    h = h * 31 + clothes(roleLook(i % RL_N, q));
    h = h * 31 + r.i(1 << 20) + q.i(1 << 20);  // the generators must have moved on by as much as ever
  }
  for (int c = 0; c < C_ROLES; c++) h = h * 31 + clothes(castLook(c, 7));
  printf("clothes %08x\n", h);
  assert(h == CLOTHES);
  puts("PASS everybody wears what he always wore");
}

static void meshes() {
  Mesh mesh;
  MB b(&mesh);
  Snap &s = *new Snap(game.shown);
  size_t top[4] = {};
  auto test = [&](const Look &l, int id) {
    for (int pose : {(int)PK_NONE, (int)PK_RUN, (int)PK_SIT, (int)PK_AIM, (int)PK_COWER, (int)PK_HANDSUP, (int)PK_FALLEN}) {
      NpcS n;
      n.id = (int16_t)id;
      n.pose = (int16_t)pose;
      n.speed = pose == PK_RUN ? 4.2f : id % 2 * 1.4f;
      n.phase = id * .7f;
      n.a = pose == PK_SIT ? 1 : .5f;
      const Skel sk = personSkel(n, l, s);
      for (int lod = 0; lod < 4; lod++) {
        mesh.clear();
        drawPerson(b, sk, l, lod);
        assert(!mesh.i.empty() && mesh.i.size() % 3 == 0 && b.st.param == 0);
        for (const auto &v : mesh.v) {
          assert(std::isfinite(dot(v.p, v.p)) && std::isfinite(dot(v.n, v.n)));
          assert(len(v.p - sk.j[J_PELVIS]) < 1.9f);
        }
        for (auto i : mesh.i) assert(i < mesh.v.size());
        top[lod] = std::max(top[lod], mesh.i.size() / 3);
      }
    }
  };
  for (int i = 0; i < 60; i++) {
    Rng r(i * 7919 + 17), q(i * 31 + 5);
    test(randomLook(r), i);
    test(roleLook(i % RL_N, q), i);
  }
  for (int c = 0; c < C_ROLES; c++) test(castLook(c, 7), 900 + c);
  printf("most triangles: near %zu, middle %zu, far %zu, a long way off %zu\n", top[0], top[1], top[2], top[3]);
  delete &s;
  puts("PASS sound meshes in seven poses at four levels");
}

// Every face at every age, with every kind of hair, beard, hat and glasses there is, from the closest level to the farthest.
static void faces() {
  Mesh mesh;
  MB b(&mesh);
  Snap &s = *new Snap(game.shown);
  size_t top[5] = {};
  int seen = 0;
  auto test = [&](const Look &l, int id) {
    NpcS n;
    n.id = (int16_t)id;
    const Skel sk = personSkel(n, l, s);
    const vec3 hd = sk.j[J_HEAD];
    for (int lod = -1; lod < 4; lod++) {
      mesh.clear();
      drawPerson(b, sk, l, lod);
      assert(!mesh.i.empty() && mesh.i.size() % 3 == 0);
      float up = -9;
      for (const auto &v : mesh.v) {
        assert(std::isfinite(dot(v.p, v.p)) && std::isfinite(dot(v.n, v.n)));
        assert(len(v.p - sk.j[J_PELVIS]) < 1.9f);
        if (lod < 3) assert(dot(v.n, v.n) > .5f && dot(v.n, v.n) < 1.5f);
        up = std::max(up, v.p.y - hd.y);
      }
      for (auto i : mesh.i) assert(i < mesh.v.size());
      assert(up > .09f && up < .26f);  // the head is there, and as high as a head with hair or a hat is
      size_t &most = top[l.hero && lod < 2 ? 0 : lod + 1];  // Dex is always at the closest level
      most = std::max(most, mesh.i.size() / 3);
      seen++;
    }
  };
  for (int k = 0; k < 16 + FC_END - FC_DEX; k++)
    for (int a = 0; a < 3; a++) {
      Rng r(k * 131 + a);
      Look l = randomLook(r);
      l.fem = k < 16 ? k > 7 : l.fem;
      l.face = k < 16 ? k % 8 : k - 8;
      l.age = a * .5f;
      for (int h = 0; h < 40; h += k ? 7 : 1) {  // one of them tries every cut, the others what falls to them
        l.hairT = h % 10, l.cut = h / 10, l.beard = l.fem ? 0 : h % 4, l.glasses = h % 2, l.specs = h % SP_N, l.hatT = h % 3 ? 0 : 1 + (h / 3 + a) % 8, l.phones = h % 5 == 1;
        test(l, k);
      }
    }
  for (int i = 0; i < 3000; i++) {  // what is drawn for the street is something that exists
    Rng r(i * 7919 + 17), q(i * 7919 + 17);
    const Look l = randomLook(r), m = randomLook(q);
    assert(l.face >= 0 && l.face < 8 && l.age >= 0 && l.age <= 1 && l.cut >= 0 && l.specs >= 0 && l.specs < SP_N);
    assert(l.face == m.face && l.age == m.age && l.cut == m.cut && l.specs == m.specs && len(l.eye - m.eye) == 0);
  }
  {  // the crowd differs in age, build, skin and hair, and what makes it differ leaves the look itself alone
    int old = 0, grey = 0, stout = 0;
    vec2 skin{9, 0}, broad{9, -9};
    for (int i = 0; i < 3000; i++) {
      Rng r(i * 7919 + 17);
      const Look l = randomLook(r);
      Look m = l;
      faceOf(m);
      assert(m.age == l.age && m.broad == l.broad && m.seat == l.seat && m.paunch == l.paunch && m.grey == l.grey && m.calm == l.calm && len(m.tone - l.tone) == 0 && len(m.skin - l.skin) == 0);
      assert(fabsf(l.broad) < 1.2f && fabsf(l.seat) < 1.7f && l.paunch >= 0 && l.grey >= 0 && l.grey <= 1 && l.calm > 0 && l.calm <= 1);
      const float light = dot(l.skin * l.tone, vec3{.3f, .5f, .2f});
      skin = {std::min(skin.x, light), std::max(skin.y, light)};
      broad = {std::min(broad.x, l.broad), std::max(broad.y, l.broad)};
      old += l.age > .5f, grey += l.grey > .2f || std::min(l.hair.x, l.hair.z) > .25f, stout += l.belly + l.paunch > 0;
    }
    printf("of 3000 in the street %d are past middle age, %d greying, %d stout; skin from %.2f to %.2f\n", old, grey, stout, skin.x, skin.y);
    assert(old > 700 && old < 1500 && grey > 300 && grey < 1200 && stout > 300 && stout < 1200 && broad.x < -.6f && broad.y > .6f);
    const Look d = skaterLook();
    assert(d.calm == 1 && d.grey == 0 && d.broad == 0 && d.seat == 0 && d.paunch == 0 && len(d.tone - vec3{1, 1, 1}) == 0);
  }
  for (int c = 0; c < C_ROLES; c++) test(castLook(c, 7), 900 + c);
  test(skaterLook(), 0);
  printf("most triangles with any face: closest %zu, near %zu, middle %zu, far %zu, a long way off %zu\n", top[0], top[1], top[2], top[3], top[4]);
  assert(top[0] <= 22000 && top[1] <= 15000 && top[2] <= 3500 && top[3] <= 650 && top[4] <= 260);
  delete &s;
  printf("PASS %d heads: every face, age, cut, hat and pair of glasses\n", seen);
}

// Who gets the closest level: the nearest two within four metres and whoever talks to Dex, for as long as nobody is clearly nearer, a part of a head at a time.
static void closest() {
  gClose = CloseUps();
  std::vector<Look> l;
  const auto ages = [](const Look &k) { return (k.age >= .42f) + (k.age >= .76f); };
  for (int i = 0; l.size() < 30; i++) {  // no two share a head
    Rng r(i * 7919 + 17);
    const Look k = randomLook(r);
    if (std::none_of(l.begin(), l.end(), [&](const Look &o) { return o.face == k.face && o.fem == k.fem && ages(o) == ages(k); }) && !closeHead(k)) l.push_back(k);
  }
  struct P {
    int who;
    float d;
    bool talks = false;
  };
  Mesh mesh;
  MB b(&mesh);
  Snap &s = *new Snap(game.shown);
  std::vector<Skel> sk;
  for (size_t i = 0; i < l.size(); i++) {
    NpcS n;
    n.id = (int16_t)i;
    sk.push_back(personSkel(n, l[i], s));
  }
  int parts = 0;
  bool off = false;
  std::set<int> last;
  auto frame = [&](std::initializer_list<P> all) {  // one frame of the game; returns who was drawn at the closest level
    gClose.frame(off);
    mesh.clear();
    const Look dex = skaterLook();
    drawPerson(b, sk[0], dex, 0);
    std::set<int> close;
    std::vector<const Look *> had;
    for (int i : last) had.push_back(&l[i]);
    std::vector<bool> there;
    for (const Look &k : l) there.push_back(closeHead(k));
    for (const P &p : all) {
      const int lod = gClose.lod(p.who + 1, l[p.who], p.d, p.talks, lodFor(p.d)), made = closeHeads();
      if (lod < 0) {
        assert(closeHead(l[p.who]));  // drawing him makes none
        close.insert(p.who);
      } else
        assert(lod == lodFor(p.d));
      drawPerson(b, sk[p.who], l[p.who], lod);
      assert(closeHeads() == made && closeHead(dex));
      for (int i : close) assert(closeHead(l[i]));  // nobody loses a head that is on the screen
    }
    for (const Look *k : had) assert(closeHead(*k));  // nor one that was there a frame ago
    int fresh = 0;
    for (size_t i = 0; i < l.size(); i++) fresh += !there[i] && closeHead(l[i]);
    assert(fresh <= 1);
    parts += fresh;
    assert(close.size() <= (size_t)CloseUps::MOST);
    return last = close;
  };
  using Set = std::set<int>;
  auto settle = [&](std::initializer_list<P> all) {
    for (int i = 0; i < 14; i++) frame(all);
    return frame(all);
  };
  assert(frame({{0, 2}, {1, 3}}).empty());  // asked for only now
  assert(frame({{0, 2}, {1, 3}}).empty());  // and now a head is made
  assert(settle({{0, 2}, {1, 3}, {2, 3.5f}, {3, 6}}) == (Set{0, 1}));
  assert(settle({{0, 2}, {1, 3}, {2, 2.4f}}) == (Set{0, 1}));     // a little nearer is not enough
  assert(settle({{0, 2}, {1, 3}, {2, 2.0f}}) == (Set{0, 2}));     // clearly nearer is
  assert(settle({{0, 4.8f}, {2, 4.8f}, {4, 4.3f}}) == (Set{0, 2}));  // kept beyond the distance at which he got it
  assert(settle({{0, 5.2f}, {2, 5.2f}, {4, 4.3f}}).empty());
  assert(settle({{0, 2}, {1, 3}}) == (Set{0, 1}));
  for (int i = 0; i < 40; i++) assert(frame({{0, 2.6f + .3f * sinf(i * .9f)}, {1, 2.6f + .3f * cosf(i * 1.3f)}, {2, 2.6f - .3f * sinf(i * 1.1f)}}) == (Set{0, 1}));  // no flicker in a knot of people
  for (int i = 0; i < 10; i++) frame({{0, 2}});  // turned away for a moment
  assert(frame({{0, 2}, {1, 3}, {2, 3}}) == (Set{0, 1}));
  assert(settle({{0, 2}, {1, 2.2f}, {5, 3, true}, {6, 6.5f, true}, {7, 4, true}}).count(5));
  assert(settle({{0, 2}, {1, 2.2f}, {5, 3, true}, {6, 6.5f, true}, {7, 4, true}}) == (Set{5, 7, 0}));  // the cast comes first
  parts = 0;
  int most = 0;
  for (int i = 8; i + 2 < 30; i++)  // one after the other comes close, each for less time than it takes to forget the last
    for (int k = 0; k < 6; k++) frame({{i, 1.5f}, {i + 1, 1.8f}, {i + 2, 1.9f, true}}), most = std::max(most, closeHeads());
  printf("%d heads made one a frame, %d of the finest in memory at most, %d now\n", parts, most, closeHeads());
  assert(parts >= 18 && most <= CloseUps::KEPT + 2);
  off = true;
  assert(settle({{0, 1}, {1, 1, true}}).empty());  // a replay looks as it always did
  gClose = CloseUps();
  delete &s;
  puts("PASS the closest level goes to the right people and nobody flickers");
}

// A planted foot stays where it is while the body moves over it.
static void feet() {
  float worst = 0;
  for (int i = 0; i < 24; i++) {
    Rng r(i * 7919 + 17);
    const Look l = randomLook(r);
    for (float v : {1.f, 1.4f, 1.8f, 3.1f, 4.5f}) {
      const float dt = 1 / 120.f, per = v > 2.1f ? TAU / strideOf(v) : 4.75f;
      Skel was{};
      for (int k = 0; k < 480; k++) {
        const Skel sk = walkSkelImpl({v * dt * k, 0, 0}, 0, per * v * dt * k / (v > 2.1f ? l.scale : 1), v, 0, 0, false, l, i, 0);
        if (k)
          for (int q : {(int)J_SOL, (int)J_SOR})
            if (sk.j[q].y < .004f && was.j[q].y < .004f && v < 2.1f) worst = std::max(worst, len(flat(sk.j[q] - was.j[q])) / (v * dt));
        was = sk;
      }
    }
  }
  printf("worst slip of a planted foot: %.3f of the walking speed\n", worst);
}

// Cloth follows the body: between two moments close together no point of anybody's clothes goes much further than his joints do, so nothing pops, flips or swims.
static void motion() {
  Mesh was, mesh;
  MB a(&was), b(&mesh);
  Snap &s = *new Snap(game.shown);
  enum { WALK, RUN, SIT, LIFT, MOVES };
  static const char *name[] = {"walking", "running", "sitting down", "raising the arms"};
  float most[MOVES] = {}, jump[MOVES] = {};
  auto test = [&](const Look &l, int id) {
    for (int move = 0; move < MOVES; move++) {
      const float dt = move < SIT ? 1 / 240.f : 1 / 200.f;
      NpcS n;
      n.id = (int16_t)id;
      const Skel down = personSkel(n, l, s);
      n.pose = PK_HANDSUP;
      const Skel up = personSkel(n, l, s);
      for (int i = 0; i <= (move < SIT ? 240 : 200); i += move < SIT ? 1 : 2) {
        const float t = i * dt;
        auto pose = [&](float t) {
          if (move == LIFT) return blendSkel(down, up, t);
          NpcS m;
          m.id = (int16_t)id;
          m.pose = (int16_t)(move == RUN ? PK_RUN : move == SIT ? PK_SIT : PK_NONE);
          m.speed = move == RUN ? 4.2f : move == WALK ? 1.4f : 0;
          m.phase = move == RUN ? 4.2f * TAU / strideOf(4.2f) * t : 4.75f * 1.4f * t;
          m.a = move == SIT ? std::min(t, .97f) : 0;
          return personSkel(m, l, s);
        };
        const Skel k0 = pose(t), k1 = pose(t + dt);
        float joints = .0004f;
        for (int j = 0; j < J_N; j++) joints = std::max(joints, len(k1.j[j] - k0.j[j]));
        for (int lod : {-1, 0, 1}) {
          was.clear(), mesh.clear();
          drawPerson(a, k0, l, lod);
          drawPerson(b, k1, l, lod);
          assert(a.st.param == 0 && b.st.param == 0);
          assert(was.v.size() == mesh.v.size() && was.i.size() == mesh.i.size());  // nothing comes or goes
          for (size_t v = 0; v < mesh.v.size(); v++) {
            const float d = len(mesh.v[v].p - was.v[v].p);
            jump[move] = std::max(jump[move], d), most[move] = std::max(most[move], d / joints);
          }
        }
      }
    }
  };
  for (int i : {0, 1, 2, 3, 7, 12, 14, 24, 26, 30, 36, 46}) {  // one of every kind of clothes
    Rng r(i * 7919 + 17);
    test(randomLook(r), i);
  }
  PlayerOutfit o;
  for (int k = 0; k < 6; k++) o.style[0] = (uint8_t)k, o.style[1] = (uint8_t)(k % 5), test(skaterLook(o), 0);
  for (int k = 0; k < MOVES; k++) {
    printf("%s: a point moves %.1f times as far as the joints at most, and %.1f cm\n", name[k], most[k], jump[k] * 100);
    assert(k == SIT ? jump[k] < .05f : most[k] < 4);  // cloth slides over the thighs when somebody sits down
  }
  delete &s;
  puts("PASS clothes move with the body");
}

// The busiest street life.draw allows: 7 people near, two of them at the closest level, 23 in the middle, 42 far and 320 a long way off, at most a third of which are in view.
static void cost() {
  Mesh mesh;
  MB b(&mesh);
  std::vector<Look> l;
  std::vector<Skel> k;
  Snap &s = *new Snap(game.shown);
  for (int i = 0; i < 180; i++) {
    Rng r(i * 7919 + 17);
    l.push_back(randomLook(r));
    NpcS n;
    n.id = (int16_t)i;
    n.speed = 1.4f;
    n.phase = (float)i;
    n.p = {(float)(i % 12), 0, (float)(i / 12)};
    k.push_back(personSkel(n, l[i], s));
  }
  std::vector<double> ms;
  for (int pass = 0; pass < 400; pass++) {
    mesh.clear();
    auto t = std::chrono::steady_clock::now();
    for (int i = 0; i < 180; i++)
      drawPerson(b, k[i], l[i], i < 2 ? -1 : i < 7 ? 0 : i < 30 ? 1 : i < 72 ? 2 : 3);
    ms.push_back(std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count());
  }
  std::sort(ms.begin(), ms.end());
  printf("full street: %zu triangles, %zu vertices, %.3f ms (median), %.3f ms (best)\n", mesh.i.size() / 3, mesh.v.size(), ms[ms.size() / 2], ms[0]);
  delete &s;
}

int main() {
  setbuf(stdout, nullptr);
  gStory = false;
  gLinuxNoAudio = true;
  linux_host::initLinuxFonts("");
  linux_host::HeadlessEgl egl;
  assert(egl.init(640, 360));
  gGlesCaps.init();
  game.init();
  looks();
  meshes();
  faces();
  closest();
  feet();
  motion();
  cost();
  W.shut();
  egl.shutdown();
}
