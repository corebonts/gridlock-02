// ./tools/run_game_test.sh tools/test_people.cpp --dev
// People: every look at every level of detail gives a sound mesh, everybody keeps the clothes he always had, faces move without breaking, and what a full street costs.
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

// What a face can do at the utmost: every weight at both ends, alone and together. Turning of the eyes as far as gazeAt lets them.
static std::vector<Expr> extremes() {
  std::vector<Expr> l;
  const auto add = [&](std::initializer_list<std::pair<float Expr::*, float>> w) {
    Expr e;
    for (const auto &[k, v] : w) e.*k = v;
    l.push_back(e);
  };
  for (float b : {.25f, .5f, .75f, 1.f})
    for (const vec2 g : {vec2{0, 0}, {EYE_YAW, 0}, {-EYE_YAW, -EYE_DOWN * .65f}, {0, -EYE_DOWN}, {0, EYE_UP}}) add({{&Expr::blink, b}, {&Expr::yaw, g.x}, {&Expr::pitch, g.y}});
  for (float y : {-EYE_YAW, 0.f, EYE_YAW})
    for (float p : {-EYE_DOWN, -.12f, EYE_UP})
      for (float n : {-1.f, 0.f, 1.f}) add({{&Expr::yaw, y}, {&Expr::pitch, p}, {&Expr::lids, n}});
  for (float j : {0.f, .15f, .36f, .6f, 1.f})
    for (float w : {-1.f, 1.f}) add({{&Expr::jaw, j}, {&Expr::lips, w}, {&Expr::smile, w}}), add({{&Expr::jaw, j}, {&Expr::lips, w}, {&Expr::smile, -w}});
  for (float b : {-1.f, 1.f})
    for (float k : {-1.f, 1.f}) add({{&Expr::brow, b}, {&Expr::knit, k}, {&Expr::lids, k}, {&Expr::jaw, .5f}, {&Expr::smile, -k}, {&Expr::blink, b > 0 ? .3f : 0}});
  return l;
}

// Every face of every age, and everybody in the cast, with every extreme expression: whole meshes that have the same vertices as at rest, lids that lie on the
// eyeballs and never in them, eyes that are really shut and really open, and teeth behind the lips.
static void expressions() {
  const std::vector<Expr> all = extremes();
  Mesh rest, mesh;
  MB a(&rest), b(&mesh);
  Snap &s = *new Snap(game.shown);
  size_t drawn = 0;
  float nearest[2] = {9, 9}, teeth[2] = {9, 0};
  const auto skin = [](const Vtx &v) { return v.m[0] == M_SKIN && v.m[3] & F_STUBBLE; };
  auto test = [&](const Look &l, int id, bool bare) {
    NpcS n;
    n.id = (int16_t)id;
    const Skel k = personSkel(n, l, s);
    const vec3 hd = k.j[J_HEAD], fw = norm(k.j[J_LOOK] - hd), up = norm(projPlane(norm(hd - k.j[J_NECK]), fw)), rt = cross(fw, up);
    const auto in = [&](vec3 p) { return vec3{dot(p - hd, fw), dot(p - hd, up), dot(p - hd, rt)}; };  // seen from the head: forward, up, right
    for (int lod = -1; lod < 4; lod++) {
      rest.clear();
      drawPerson(a, k, l, lod);
      const bool eyes = lod < 1;
      std::vector<vec3> r0(rest.v.size()), r1(rest.v.size());
      for (size_t i = 0; i < r0.size(); i++) r0[i] = in(rest.v[i].p);
      vec3 ball[2], axis[2];
      float R = 0;
      std::vector<uint32_t> wet[2], lid[2], front[2], row;  // of each eye: vertices of the ball, triangles of the lids, and all the skin around it. row: see below
      if (eyes) {
        for (uint32_t i = 0; i < r0.size(); i++)
          if (rest.v[i].m[0] == M_SKIN && rest.v[i].m[3] & F_WET) wet[r0[i].z > 0].push_back(i);
        assert(wet[0].size() > 40 && wet[0].size() == wet[1].size());
        const auto &o = rest.v;
        const uint32_t p = wet[1].front(), q = wet[1].back();  // the pupil and the rim: where their normals start from is the middle
        R = dot(o[p].p - o[q].p, o[p].n - o[q].n) / dot(o[p].n - o[q].n, o[p].n - o[q].n) * len(o[q].n);  // the normals are as long as the head is large
        assert(R > .015f && R < .03f);
        for (int e : {0, 1}) {
          ball[e] = in(o[wet[e].back()].p - norm(o[wet[e].back()].n) * R);
          axis[e] = norm(r0[wet[e].front()] - ball[e]);
          for (size_t t = 0; t < rest.i.size(); t += 3) {
            const uint32_t *x = &rest.i[t];
            const vec3 c = (r0[x[0]] + r0[x[1]] + r0[x[2]]) / 3.f - ball[e];
            if (!(skin(o[x[0]]) && skin(o[x[1]]) && skin(o[x[2]])) || c.x < 0 || len(vec3{0, c.y, c.z}) > .034f) continue;
            front[e].push_back((uint32_t)t);
            float lo = 9;
            for (int j = 0; j < 3; j++) lo = std::min(lo, len(r0[x[j]] - ball[e]) - R);
            if (lo > .0002f && std::max(x[0], std::max(x[1], x[2])) < wet[0].front()) lid[e].push_back((uint32_t)t);  // not the inner edges, which end in the ball, nor the brows, which come after the eyes
          }
          assert(lid[e].size() > 30);
        }
        for (uint32_t i = 0; i < r0.size(); i++)
          if (skin(o[i]) && fabsf(r0[i].z) < .004f && r0[i].y < -.05f && r0[i].y > -.08f && r0[i].x > .05f) row.push_back(i);
      }
      const auto covered = [&](int e, vec3 p) {  // by skin that lies in front of it
        for (uint32_t t : front[e]) {
          const vec3 x = r1[rest.i[t]] - p, y = r1[rest.i[t + 1]] - p, z = r1[rest.i[t + 2]] - p;
          const float u = y.y * z.z - y.z * z.y, v = z.y * x.z - z.z * x.y, w = x.y * y.z - x.z * y.y, sum = u + v + w;
          if (fabsf(sum) > 1e-12f && u / sum >= -1e-4f && v / sum >= -1e-4f && w / sum >= -1e-4f && (x.x * u + y.x * v + z.x * w) / sum > 0) return true;
        }
        return false;
      };
      for (const Expr &x : all) {
        mesh.clear();
        drawPerson(b, k, l, lod, x);
        assert(mesh.v.size() == rest.v.size() && mesh.i == rest.i);
        for (size_t i = 0; i < mesh.v.size(); i++) {
          const Vtx &v = mesh.v[i];
          assert(std::isfinite(dot(v.p, v.p)) && std::isfinite(dot(v.n, v.n)) && (lod > 2 || (dot(v.n, v.n) > .5f && dot(v.n, v.n) < 1.5f)));
          assert(len(v.p - rest.v[i].p) < .04f);
          r1[i] = in(v.p);
        }
        drawn++;
        if (!eyes || !bare) continue;
        for (int e : {0, 1}) {
          for (uint32_t t : lid[e]) {
            const vec3 p = r1[mesh.i[t]] - ball[e], q = r1[mesh.i[t + 1]] - ball[e], o = r1[mesh.i[t + 2]] - ball[e];
            for (vec3 c : {p, (p + q) * .5f, (q + o) * .5f, (o + p) * .5f, (p + q + o) / 3.f})
              if (len(cross(c, axis[e])) < R * .85f) nearest[lod + 1] = std::min(nearest[lod + 1], len(c) - R);  // the ball ends beyond that
          }
          const vec3 pupil = r1[wet[e].front()];
          if (x.blink == 1) {
            for (uint32_t i : wet[e])
              if (len(r0[i] - r0[wet[e].front()]) < .0165f) assert(covered(e, r1[i]));  // nothing shows of a closed eye
          } else if (x.blink == 0 && x.lids <= 0 && (x.yaw == 0 || fabsf(x.pitch) < .13f))
            assert(!covered(e, pupil));  // and of an open one the pupil does, wherever it looks
        }
        // the teeth: in the middle of the mouth four points coincide at rest, and two of them come down when it opens, but not onto the lower lip
        float top = -9, tip = 9, low = -9;
        for (uint32_t i : row) {
          int same = 0;
          for (uint32_t j : row) same += len(r0[i] - r0[j]) < 1e-6f;
          if (same == 4) top = std::max(top, r1[i].y), tip = std::min(tip, r1[i].y);
        }
        assert(top > -9);
        for (uint32_t i : row) {
          bool under = false;
          for (uint32_t j : row) {
            int same = 0;
            for (uint32_t q : row) same += len(r0[j] - r0[q]) < 1e-6f;
            if (same == 4 && fabsf(r0[i].z - r0[j].z) < 1e-5f && r0[i].y < r0[j].y - .001f && r0[i].y > r0[j].y - .0035f && fabsf(r0[i].x - r0[j].x) < .003f) under = true;
          }
          if (under) low = std::max(low, r1[i].y);
        }
        if (x.jaw == 0) assert(top - tip < .0045f);  // as uneven as the lips themselves
        if (x.jaw > .1f) assert(tip > low);
        if (x.jaw == .6f) teeth[0] = std::min(teeth[0], top - tip), teeth[1] = std::max(teeth[1], top - tip);
      }
    }
  };
  for (int f = 0; f < 16 + FC_END - FC_DEX; f++)
    for (int age = 0; age < 3; age++) {
      Look l;
      l.fem = f < 16 ? f > 7 : f % 2;
      l.face = f < 16 ? f % 8 : f - 8;
      l.age = age * .5f, l.hairT = 3, l.beard = l.fem ? 0 : age, l.hatT = 0;
      test(l, f, true);
    }
  for (int c = 0; c < C_ROLES; c++) test(castLook(c, 7), 900 + c, false);
  test(skaterLook(), 0, false);
  printf("lids stay %.2f mm in front of the ball at the closest level and %.2f mm at the near one; teeth of %.1f to %.1f mm in a mouth that shouts\n", nearest[0] * 1000, nearest[1] * 1000, teeth[0] * 1000, teeth[1] * 1000);
  assert(nearest[0] > 0 && nearest[1] > -.0002f && teeth[0] > .003f && teeth[1] < .009f);
  delete &s;
  printf("PASS %zu expressions: the same vertices as at rest, eyes that shut and open, lids in front of the ball\n", drawn);
}

// A face is a matter of the time and of whose it is, whatever was asked before, and it blinks and looks about at a human pace.
static void alive() {
  const auto same = [](const Expr &a, const Expr &b) { return !memcmp(&a, &b, sizeof a); };
  const auto sound = [](const Expr &e) {
    assert(e.blink >= 0 && e.blink <= 1 && e.jaw >= 0 && e.jaw <= 1 && fabsf(e.yaw) <= EYE_YAW && e.pitch <= EYE_UP && e.pitch >= -EYE_DOWN);
    for (float v : {e.lids, e.lips, e.brow, e.knit, e.smile}) assert(v >= -1 && v <= 1);
  };
  Snap &s = *new Snap(game.shown);
  for (auto &n : s.npc) n.id = -1;
  std::vector<Expr> was;
  float wide = 0;
  const auto one = [&](int i, bool again) {
    NpcS &n = s.npc[i % 7];
    Rng r(i * 7919 + 17);
    const Look l = randomLook(r);
    static const int pose[] = {PK_NONE, PK_NONE, PK_SIT, PK_RUN, PK_COWER, PK_HANDSUP, PK_AIM, PK_PUNCH, PK_FALLEN};
    static const int hold[] = {HD_NONE, HD_CALL, HD_TEXT, HD_PAPER, HD_SMOKE, HD_EAT, HD_MAP, HD_TONGS, HD_FOLD, HD_LIMP, HD_NONE};
    n = NpcS();
    n.id = (int16_t)i;
    n.pose = (int16_t)pose[i % 9], n.hold = (int16_t)hold[i % 11];
    n.phone = n.hold ? 1 : 0, n.talk = i % 3 == 0, n.cheer = i % 5 == 0, n.react = i % 13 == 0, n.gaze = i % 4 ? 0 : .3f, n.a = .5f, n.b = i % 2;
    s.t = 100 + (i * 37 % 1000) * .061f;
    const Skel k = personSkel(n, l, s);
    const vec3 h = k.j[J_HEAD];
    s.sk.j[J_HEAD] = h + norm(k.j[J_LOOK] - h) * (.8f + i % 5) + vec3{0, (i % 7 - 4) * .2f, (i % 3 - 1) * .3f};
    s.flags = 0;
    const Expr e = npcFace(n, k, s, s.sk.j[J_HEAD], 0);
    n.id = -1;
    sound(e);
    wide = std::max(wide, e.jaw);
    if (again) assert(same(e, was[i]));
    else was.push_back(e);
  };
  for (int i = 0; i < 4000; i++) one(i, false);
  for (int i = 4000; i-- > 0;) one(i, true);  // backwards, as a replay may go
  delete &s;
  float least = 99, most = 0, sum = 0, longest = 0;
  size_t shut = 0, all = 0;
  bool differ = false;
  for (int id = 0; id < 300; id++) {
    int n = 0, run = 0;
    float b = 0;
    for (int i = 0; i < 120 * 120; i++) {
      const float t = 100 + i / 120.f, now = blinkAt(t, id);
      assert(now >= 0 && now <= 1 && now == blinkAt(t, id));
      differ |= now != blinkAt(t, id + 1);
      n += now > .5f && b <= .5f;
      run = now > .5f ? run + 1 : 0;
      longest = std::max(longest, run / 120.f);
      shut += now > .5f, all++;
      b = now;
      if (i % 40 == 0) {
        Expr e, f;
        const vec2 to{.2f, -.5f};
        gazeAt(e, t, id, i % 80 ? &to : nullptr, .75f), chatter(e, t, id, 1.6f), sound(e);
        gazeAt(f, t, id, i % 80 ? &to : nullptr, .75f), chatter(f, t, id, 1.6f);
        assert(same(e, f));
      }
    }
    least = std::min(least, n * .5f), most = std::max(most, n * .5f), sum += n * .5f;
  }
  const float share = (float)shut / all;
  printf("%.1f blinks a minute, %.1f to %.1f from one person to the next, %.0f ms at most, eyes shut %.1f%% of the time; widest mouth in the street %.2f\n", sum / 300, least, most, longest * 1000, share * 100, wide);
  assert(differ && sum / 300 > 10 && sum / 300 < 22 && least > 5 && most < 35 && longest < .45f && share < .05f && wide < .8f);
  // a line of text moves the mouth from its beginning to its end and shuts it at both
  const char *line = "Listen to me. I drove a cab in this town for thirty years.";
  float open = 0;
  for (float t = -.5f; t < 5; t += .01f) {
    Expr e;
    sayLine(e, line, t, 4);
    sound(e);
    if (t <= 0 || t >= 4) assert(e.jaw == 0 && e.lips == 0);
    open = std::max(open, e.jaw);
  }
  assert(open > .15f && open < .5f);
  puts("PASS the same moment gives the same face, and eyes and mouths move at a human pace");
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

// A planted foot stays where it is while the body moves over it, with the phase running as the game runs it: Life::stride for the crowd, strideOf for the police and the cast.
static void feet() {
  Snap &s = *new Snap(game.shown);
  static const char *name[] = {"the crowd", "the police", "the cast"};
  for (int who = 0; who < 3; who++) {
    float worst[2] = {};
    for (int i = 0; i < 60; i++) {
      Rng r(i * 7919 + 17), q(i * 31 + 5);
      const Look l = who == 0 ? randomLook(r) : who == 1 ? roleLook(RL_COP, q) : castLook(i % C_ROLES, 7);
      for (float v : {.9f, 1.f, 1.4f, 1.8f, 2.05f, 3.1f, 4.5f}) {
        const float dt = 1 / 120.f, rate = who || v > 2.1f ? TAU / strideOf(v) : 4.75f / l.scale;
        Skel was{};
        for (int k = 0; k < 360; k++) {
          NpcS n;
          n.id = (int16_t)(who == 2 ? 900 + i % C_ROLES : i);
          n.speed = v, n.phase = rate * v * dt * k, n.p = {v * dt * k, 0, 0};
          s.t = 50 + k * dt;
          const Skel sk = who ? npcSkel(n, l, s, strideOf(v)) : personSkel(n, l, s);
          if (k)
            for (int f : {(int)J_SOL, (int)J_SOR})
              if (sk.j[f].y < .004f && was.j[f].y < .004f) worst[v > 2.1f] = std::max(worst[v > 2.1f], len(flat(sk.j[f] - was.j[f])) / (v * dt));
          was = sk;
        }
      }
    }
    printf("worst slip of a planted foot of %s: %.4f of the speed walking, %.4f running\n", name[who], worst[0], worst[1]);
    assert(worst[0] < .009f && worst[1] < .009f);
  }
  delete &s;
  puts("PASS planted feet stay where they are");
}

// How people carry themselves: bones keep their length, nothing jumps, feet move only when they are lifted, the same moment always gives the same pose, whatever
// the clock of the game says, and no two people stand alike.
static void bearing() {
  Snap &s = *new Snap(game.shown);
  static const int bone[][2] = {{J_PELVIS, J_CHEST}, {J_CHEST, J_NECK}, {J_NECK, J_HEAD}, {J_HEAD, J_LOOK}, {J_PELVIS, J_HIPL}, {J_PELVIS, J_HIPR}, {J_HIPL, J_KNL}, {J_HIPR, J_KNR}, {J_KNL, J_ANL},
                                {J_KNR, J_ANR}, {J_SHL, J_ELL}, {J_SHR, J_ELR}, {J_ELL, J_HAL}, {J_ELR, J_HAR}, {J_ANL, J_TOEL}, {J_ANR, J_TOER}, {J_ANL, J_SOL}, {J_ANR, J_SOR}};
  static const float size[] = {.36f, .145f, .140f, .2f, 0, 0, THIGH, THIGH, SHIN, SHIN, UARM, UARM, FARM, FARM, .15f, .15f, ANKLE, ANKLE};
  const auto same = [](const Skel &a, const Skel &b) { return !memcmp(&a, &b, sizeof a); };
  enum { STAND, SEAT, GO, WALK, WAYS };
  static const char *name[] = {"standing", "sitting", "setting off and stopping", "walking"};
  float fast[WAYS][2] = {}, drag = 0, sway = 0;
  int used[2] = {};  // hands that hang, and hands that do something else
  for (int i = 0; i < 150; i++) {
    Rng r(i * 7919 + 17);
    const Look l = i < 140 ? randomLook(r) : castLook(i % C_ROLES, 7);
    const int id = i < 140 ? i : 900 + i % C_ROLES;
    for (int way = 0; way < WAYS; way++) {
      Skel was{};
      float phase = (float)i, still = 0;
      vec3 p{}, lo{9, 9, 9}, hi{-9, -9, -9};
      for (int k = 0; k < 60 * 45; k++) {
        NpcS n;
        n.id = (int16_t)id;
        n.pose = way == SEAT ? PK_SIT : PK_NONE, n.a = 1;
        n.speed = way == GO ? 1.4f * sat(.5f + 1.1f * sinf(k / 60.f * .8f + i)) : way == WALK ? 1.4f : 0;
        phase += n.speed / 60 * 4.75f / l.scale, p.x += n.speed / 60;
        n.phase = phase, n.p = p + vec3{0, way == SEAT ? .47f : 0, 0};
        s.t = 200 + k / 60.f;
        gTime = (float)k;  // must not matter
        const Skel sk = personSkel(n, l, s);
        for (int b = 0; b < 18; b++) {
          const float want = size[b] ? size[b] : sqrtf(.095f * .095f + .03f * .03f), is = len(sk.j[bone[b][1]] - sk.j[bone[b][0]]) / l.scale;
          assert(std::isfinite(is) && fabsf(is - want) < (size[b] ? 2e-4f : .012f));  // the hips tilt a little against the trunk
        }
        for (int j = 0; j < J_N && k; j++) {
          const float v = len(sk.j[j] - was.j[j] - vec3{n.speed / 60, 0, 0}) * 60;
          float &top = fast[way][j == J_HAL || j == J_HAR || j == J_PML || j == J_PMR || j == J_ELL || j == J_ELR];
          if (way != GO || (j < J_HIPL || (j > J_ANR && j > J_SOR))) top = std::max(top, v);  // legs have to hurry when he sets off
        }
        if (way == STAND) {
          for (int f : {(int)J_SOL, (int)J_SOR})
            if (k && sk.j[f].y < .0005f && was.j[f].y < .0005f) drag = std::max(drag, len(flat(sk.j[f] - was.j[f])) * 60);
          const vec3 c = sk.j[J_PELVIS] - p;
          lo = {std::min(lo.x, c.x), std::min(lo.y, c.y), std::min(lo.z, c.z)}, hi = {std::max(hi.x, c.x), std::max(hi.y, c.y), std::max(hi.z, c.z)};
          still = hi.z - lo.z;
          used[sk.j[J_HAL].y > sk.j[J_PELVIS].y - .05f * l.scale]++;
        }
        was = sk;
        if (k % 97 == 0) {
          gTime = -3.f * k;
          assert(same(sk, personSkel(n, l, s)));
          if (i < 139 && way == STAND) {
            n.id++;
            assert(!same(sk, personSkel(n, l, s)));
          }
        }
      }
      if (way == STAND) sway = std::max(sway, still), assert(still > .01f && still < .12f);  // everybody shifts his weight in three quarters of a minute, nobody reels
    }
  }
  for (int w = 0; w < WAYS; w++) printf("%s: hands and elbows move at %.2f m/s at most, everything else at %.2f\n", name[w], fast[w][1], fast[w][0]);
  printf("somebody who stands moves his hips by %.1f cm at most and drags a foot at %.4f m/s at most; the left hand is busy %.0f%% of the time\n", sway * 100, drag, 100.f * used[1] / (used[0] + used[1]));
  assert(fast[STAND][0] < .55f && fast[STAND][1] < 1.4f && fast[SEAT][0] < .45f && fast[SEAT][1] < .4f && fast[GO][1] < 3.5f && fast[GO][0] < .8f && drag < .05f);
  // Dex too, at every pace
  float dex = 0;
  const Look d = skaterLook();
  for (float v : {0.f, 1.2f, 3.f, 6.f}) {
    Skel was{};
    for (int k = 0; k < 60 * 30; k++) {
      Move m;
      m.speed = v, m.phase = TAU / strideOf(v) * v * k / 60;
      const Skel sk = solveBody(moveBody({}, 0, m, d, k / 60.f));
      if (k && v == 0)
        for (int j = 0; j < J_N; j++) dex = std::max(dex, len(sk.j[j] - was.j[j]) * 60);
      for (vec3 q : sk.j) assert(std::isfinite(dot(q, q)));
      was = sk;
    }
  }
  assert(dex > .005f && dex < .3f);
  // A bag in the right hand stays down while the other hand goes up
  int bags = 0;
  for (int i = 0; i < 400; i++) {
    Rng r(i * 7919 + 17);
    const Look l = randomLook(r);
    if (!loaded(l)) continue;
    bags++;
    for (int pose : {(int)PK_NONE, (int)PK_HANDSUP, (int)PK_AIM, (int)PK_RUN, (int)PK_PUNCH, (int)PK_COWER})
      for (int hold : {(int)HD_NONE, (int)HD_CALL, (int)HD_CAMERA, (int)HD_FOLD, (int)HD_DANCE, (int)HD_HAIL})
        for (int k = 0; k < 12; k++) {
          NpcS n;
          n.id = (int16_t)i, n.pose = (int16_t)pose, n.kit = KT_LEFT, n.hold = (int8_t)hold, n.phone = 1, n.talk = k % 2;
          n.speed = pose == PK_RUN ? 4.2f : 0, n.phase = k * .5f, n.a = pose == PK_AIM ? 0 : k / 12.f, n.b = pose == PK_PUNCH ? k % 4 : pose == PK_RUN ? .85f : 0;
          s.t = 20 + k * 1.7f;
          const Skel sk = personSkel(n, l, s);
          const float hand = sk.j[J_HAR].y;
          if (pose == PK_COWER) assert(hand > .32f && hand < .44f);  // it stands on the ground beside him
          else assert(hand < sk.j[J_SHR].y - .28f * l.scale && hand < sk.j[J_PELVIS].y + .12f);
        }
  }
  printf("%d people carry a bag, and it stays down\n", bags);
  gTime = s.t;
  delete &s;
  puts("PASS people move like themselves, smoothly, and the same in a replay");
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
  std::vector<NpcS> n(180);
  for (int i = 0; i < 180; i++) n[i].id = (int16_t)i, n[i].speed = i % 3 ? 1.4f : 0, n[i].phase = (float)i;
  double best = 1e9;
  for (int pass = 0; pass < 200; pass++) {
    s.t = pass * .1f;
    auto t = std::chrono::steady_clock::now();
    for (int i = 0; i < 180; i++) k[i] = personSkel(n[i], l[i], s);
    best = std::min(best, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count());
  }
  printf("their skeletons: %.3f ms (best)\n", best);
  delete &s;
}

// Shared out over several threads, a crowd has to come out as it does one body after another. The first round starts with nothing made yet.
static void shared() {
  static CrowdMesh one(0), several(3);
  std::vector<Look> l(180);
  std::vector<Figure> all;
  Snap &s = *new Snap(game.shown);
  for (int i = 0; i < 180; i++) {
    Rng r(i * 104729 + 5);
    l[i] = randomLook(r);
  }
  Mesh a, b;
  MB to(&a), by(&b);
  for (int pass = 0; pass < 40; pass++) {
    all.clear();
    for (int i = 0; i < 180; i++) {
      NpcS n;
      n.id = (int16_t)i;
      n.speed = i % 4 ? 1.4f : 0;
      n.phase = i + pass * .37f;
      n.p = {(float)(i % 12), 0, (float)(i / 12)};
      const int who = (i + pass * 7) % 180;  // everybody gets to every level
      all.push_back({personSkel(n, l[who], s), &l[who], {}, i < 2 ? -1 : i < 7 ? 0 : i < 30 ? 1 : i < 72 ? 2 : 3});
    }
    a.clear(), b.clear();
    several.draw(by, all);
    one.draw(to, all);
    assert(a.v.size() == b.v.size() && a.i == b.i);
    assert(!memcmp(a.v.data(), b.v.data(), a.v.size() * sizeof(Vtx)));
  }
  delete &s;
  puts("shared over threads: the same");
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
  shared();
  looks();
  meshes();
  faces();
  expressions();
  alive();
  closest();
  feet();
  bearing();
  motion();
  cost();
  W.shut();
  egl.shutdown();
  return 0;
}
