// ./tools/run_game_test.sh tools/test_people.cpp --dev
// People: every look at every level of detail gives a sound mesh, everybody keeps the clothes he always had, and what a full street costs.
#include "src/gridlock.cpp"
#define main gridlock_host_main
#include "linux/linux_main.cpp"
#undef main
#include <cassert>
#include <chrono>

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
        if (lod > 2) drawFar(b, sk, l);
        else drawPerson(b, sk, l, lod);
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
  printf("most triangles: near %zu, middle %zu, far %zu, drawFar %zu\n", top[0], top[1], top[2], top[3]);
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
      if (lod > 2) drawFar(b, sk, l);
      else drawPerson(b, sk, l, lod);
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
  for (int c = 0; c < C_ROLES; c++) test(castLook(c, 7), 900 + c);
  test(skaterLook(), 0);
  printf("most triangles with any face: closest %zu, near %zu, middle %zu, far %zu, drawFar %zu\n", top[0], top[1], top[2], top[3], top[4]);
  assert(top[0] <= 22000 && top[1] <= 15000 && top[2] <= 3500 && top[3] <= 650 && top[4] <= 260);
  delete &s;
  printf("PASS %d heads: every face, age, cut, hat and pair of glasses\n", seen);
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

// The busiest street life.draw allows: 7 people near, 23 in the middle, 42 far and 320 as drawFar at most a third of which are in view.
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
      if (i < 72) drawPerson(b, k[i], l[i], i < 7 ? 0 : i < 30 ? 1 : 2);
      else drawFar(b, k[i], l[i]);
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
  feet();
  motion();
  cost();
  W.shut();
  egl.shutdown();
}
