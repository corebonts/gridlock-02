// Run with ./tools/run_game_test.sh tools/test_traffic.cpp --dev
// Or via ./tools/run_all_tests.sh traffic
#include "src/gridlock.cpp"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <map>
#include <set>
#include <string>

static int findLane(int wantDs, bool requireMultiLane = false, int wantRoadKind = -1) {
  for (int i = 0; i < (int)gMap.lane.size(); i++) {
    const Lane &l = gMap.lane[i];
    if (l.link || l.len < 45.f || traffic.geo[i].shut) continue;
    if (requireMultiLane && l.right < 0) continue;
    const Road &rd = gMap.road[l.road];
    if (wantRoadKind >= 0 && rd.kind != wantRoadKind) continue;
    if (wantDs >= 0 && districtAt(l.p[l.p.size() / 2] + vec3{0, 5, 0}) != wantDs) continue;
    return i;
  }
  return -1;
}

static void resetTrafficState() {
  for (auto &a : traffic.ag) a = Traffic::Agent();
  for (int i = 0; i < VEH_MAX; i++) {
    if (cars.v[i].on) cars.remove(i);
    traffic.slot[i] = 0;
  }
  traffic.stray.clear();
  traffic.sort();
  traffic.obstacles();
}

static int placeAgent(int lane, float s, int kind, float rude = .2f, float v = 6.f) {
  int idx = -1;
  for (int i = 0; i < Traffic::AG; i++)
    if (!traffic.ag[i].on) {
      idx = i;
      break;
    }
  assert(idx >= 0);
  Traffic::Agent &a = traffic.ag[idx];
  a = Traffic::Agent();
  a.on = true;
  a.kind = (uint8_t)kind;
  a.gen = ++cars.gens;
  a.drv = DR_CIVIL;
  a.plan[0] = lane;
  a.s = s;
  a.v = v;
  a.rude = rude;
  a.pace = 1.f;
  a.A = 2.2f;
  a.head = 1.2f;
  a.s0 = 2.0f;
  a.off = 1.0f;
  a.age = 10.f;
  a.mindT = 5.f;
  a.at = traffic.tick;
  traffic.extend(a, 0);
  traffic.stand(a);
  return idx;
}

static void testDistribution() {
  gEnv.hour = 14.f;
  hero.heat = 0;
  traffic.r = Rng(12345);

  auto sample = [&](int lane, int N) {
    std::map<int, int> cnt;
    for (int i = 0; i < N; i++) cnt[traffic.kindFor(lane)]++;
    return cnt;
  };

  const int lMid = findLane(DS_MIDTOWN, true, RK_AVENUE);
  const int lHell = findLane(DS_HELLS, false, RK_AVENUE);
  const int lFreight = findLane(DS_FREIGHT);
  const int lHamilton = findLane(DS_HAMILTON);
  const int lNJ = findLane(DS_JERSEY, false, RK_JERSEY);
  assert(lMid >= 0 && lHell >= 0 && lNJ >= 0);
  assert(lFreight >= 0 && lHamilton >= 0);

  const int N = 6000;
  auto cMid = sample(lMid, N);
  auto cNJ = sample(lNJ, N);
  auto cFreight = sample(lFreight, N);
  auto cHell = sample(lHell, N);

  const int midCabs = cMid[VK_CAB] + cMid[VK_OLDCAB];
  printf("  Midtown cabs=%.2f%% sed=%.2f%% box=%.2f%% cpe=%.2f%% wgn=%.2f%% pkp=%.2f%% hatch=%.2f%%\n",
         100.f * midCabs / N, 100.f * cMid[VK_SEDAN] / N, 100.f * cMid[VK_BOXSEDAN] / N,
         100.f * cMid[VK_COUPE] / N, 100.f * cMid[VK_WAGON] / N, 100.f * cMid[VK_PICKUP] / N,
         100.f * cMid[VK_HOTHATCH] / N);
  printf("  NJ sed=%.2f%% box=%.2f%% cpe=%.2f%% wgn=%.2f%% pkp=%.2f%% hatch=%.2f%% cmp=%.2f%% suv=%.2f%%\n",
         100.f * cNJ[VK_SEDAN] / N, 100.f * cNJ[VK_BOXSEDAN] / N, 100.f * cNJ[VK_COUPE] / N,
         100.f * cNJ[VK_WAGON] / N, 100.f * cNJ[VK_PICKUP] / N, 100.f * cNJ[VK_HOTHATCH] / N,
         100.f * cNJ[VK_COMPACT] / N, 100.f * cNJ[VK_SUV] / N);
  printf("  Freight truck=%.2f%% cab=%.2f%% | Hells box=%.2f%%\n",
         100.f * cFreight[VK_TRUCK] / N, 100.f * cFreight[VK_CAB] / N, 100.f * cHell[VK_BOXSEDAN] / N);

  assert(midCabs * 100.f / N <= 36.f);
  for (int k : {VK_SEDAN, VK_BOXSEDAN, VK_COUPE, VK_WAGON, VK_PICKUP, VK_HOTHATCH, VK_COMPACT, VK_SUV}) {
    const float pm = 100.f * cMid[k] / N;
    const float pn = 100.f * cNJ[k] / N;
    if (pm < 2.0f || pn < 4.0f) {
      printf("  FAIL kind=%s mid=%.2f%% nj=%.2f%%\n", VEH[k].name, pm, pn);
      assert(false);
    }
  }
  assert(cFreight[VK_TRUCK] > cMid[VK_TRUCK]);

  // Verify NJ/pier extraSpots dynamically include every civilian extension car with parkedWeight > 0
  std::set<int> njSpotKinds;
  for (const auto &sp : traffic.spot)
    if (sp.kind >= 0 && sp.p.x < -1200.f) njSpotKinds.insert(sp.kind);
  for (int ek = VK_EXT_FIRST; ek < VK_N; ek++) {
    const VehExtMeta &m = vehMeta(ek);
    if (VEH[ek].cls != VC_CAR || m.isService || isTaxiKind(ek) || isEmergencySirenKind(ek) || m.spawn.parkedWeight <= 0 || m.spawn.njWeight <= .2f) continue;
    if (!njSpotKinds.count(ek)) {
      printf("  FAIL missing civilian ext %s in NJ parked spots\n", VEH[ek].name);
      assert(false);
    }
  }
  puts("  distribution ok");
}

static void testNonManhattanSignals() {
  int njCount = 0, casinoCount = 0, edrCount = 0;
  for (size_t i = 0; i < gMap.node.size(); i++) {
    const Junction &j = gMap.node[i];
    if (!j.signal) continue;
    const bool isCasino = CasinoCity::contains(j.p);
    const bool isEdr = fabsf(j.p.x - EDR_X) < 1.f;
    const bool isNj = j.p.x < -1300.f && !isCasino;
    if (!isCasino && !isEdr && !isNj) continue;
    std::vector<Kit::SignalHead> heads;
    Kit::signalHeads((int)i, heads);
    int overhead = 0;
    for (const auto &h : heads) overhead += !h.walk && h.p.y > j.p.y + 4.f;
    if (overhead < 4) {
      printf("  FAIL signal node %zu at (%.1f, %.1f, %.1f) has only %zu heads (%d overhead)\n", i, j.p.x, j.p.y, j.p.z, heads.size(), overhead);
      assert(false);
    }
    njCount += isNj;
    casinoCount += isCasino;
    edrCount += isEdr;
  }
  {
    const int mn = gMap.grid[A6][46];
    assert(mn >= 0 && gMap.node[mn].signal);
    std::vector<Kit::SignalHead> heads;
    Kit::signalHeads(mn, heads);
    int overhead = 0;
    for (const auto &h : heads) overhead += !h.walk && h.p.y > gMap.node[mn].p.y + 4.f;
    if (overhead < 2) {
      printf("  FAIL Manhattan signal node A6/46 has only %zu heads (%d overhead)\n", heads.size(), overhead);
      assert(false);
    }
  }
  printf("  non-Manhattan signal nodes ok: NJ=%d Casino=%d EDR=%d (+ Manhattan A6/46 overhead)\n", njCount, casinoCount, edrCount);
  assert(njCount >= 5 && casinoCount >= 1 && edrCount == 4);
}

static void testFootCopObstacle() {
  resetTrafficState();
  const int lane = findLane(DS_MIDTOWN, true, RK_AVENUE);
  assert(lane >= 0);
  const int ai = placeAgent(lane, 25.f, VK_SEDAN, .2f, 8.f);
  const Traffic::Agent &a = traffic.ag[ai];
  vec3 copP, copD;
  traffic.eval(lane, 36.f, copP, copD);

  Snap snap;
  snap.t = gTime;
  for (auto &n : snap.npc) n.id = -1;
  NpcS &cn = snap.npc[NPC_N];
  cn.id = 20001;
  cn.p = copP;
  cn.yaw = 0;
  cn.speed = 0;
  cn.pose = PK_NONE;
  recd.push(snap);

  hero.mode = PM_CAR;
  hero.p = copP + vec3{100, 0, 100};
  traffic.sort();
  traffic.obstacles();

  bool foundCop = false;
  for (const auto &o : traffic.ob)
    if (o.who == 2000 + NPC_N) foundCop = true;
  assert(foundCop);

  traffic.think(ai);
  assert(a.foe == 2000 + NPC_N || a.want < 0.f);
  printf("  foot cop obstacle ok (foe=%d want=%.2f)\n", a.foe, a.want);
}

static void testSirenAndBeaconReactions() {
  resetTrafficState();
  const int lane = findLane(DS_MIDTOWN, true, RK_AVENUE);
  assert(lane >= 0);
  const Lane &l = gMap.lane[lane];
  const float sA = l.len * .55f;
  const int ai = placeAgent(lane, sA, VK_SEDAN, .3f, 6.f);
  Traffic::Agent &a = traffic.ag[ai];
  vec3 pBehind, dBehind;
  traffic.eval(lane, sA - 18.f, pBehind, dBehind);

  // Stationary emergency siren behind traffic must trigger yielding
  const int cop = cars.spawn(VK_POLICE, pBehind, atan2f(dBehind.z, dBehind.x), VM_SIM);
  assert(cop >= 0);
  cars.v[cop].siren = true;
  cars.v[cop].v = {0, 0, 0};
  cars.v[cop].driver = DR_PLAYER;
  hero.veh = cop;
  hero.mode = PM_CAR;
  hero.p = pBehind;
  traffic.tick = 14;  // next step hits tick % 15 == 0
  traffic.last = hero.p;
  traffic.step(DT, hero.p);
  assert(a.way > 0.f);
  if (l.len - a.s < 48.f) assert(a.clear > 0.f);
  float leftMax = 0, rightMax = 0;
  const Road &rd = gMap.road[l.road];
  const float midOff = (!rd.back.empty() && l.n0 == rd.n1) ? rd.back[l.idx] : rd.fwd[l.idx];
  const float curb = rd.hw - (rd.kind == RK_BRIDGE || rd.kind == RK_TUNNEL || l.spd > 16 ? .55f : 2.35f);
  rightMax = l.right >= 0 ? 2.1f : std::max(0.f, curb - midOff - VEH[VK_SEDAN].half.z);
  leftMax = l.left >= 0 ? 2.1f : rd.back.empty() ? std::max(0.f, curb + midOff - VEH[VK_SEDAN].half.z) : std::max(0.f, midOff - VEH[VK_SEDAN].half.z - .2f);
  assert(a.latT <= rightMax + .001f && a.latT >= -leftMax - .001f);

  // Amber work beacon (bucket truck) must NOT trigger siren yielding
  cars.remove(cop);
  a.way = 0.f;
  a.clear = 0.f;
  a.latT = 0.f;
  const int bt = cars.spawn(VK_BUCKET_TRUCK, pBehind, atan2f(dBehind.z, dBehind.x), VM_SIM);
  assert(bt >= 0);
  cars.v[bt].siren = true;
  cars.v[bt].v = dBehind * 10.f;
  cars.v[bt].driver = DR_PLAYER;
  hero.veh = bt;
  traffic.tick = 14;
  traffic.step(DT, hero.p);
  assert(a.way == 0.f && a.clear == 0.f);
  cars.remove(bt);
  hero.veh = -1;

  // Life::roadClear rejects crossing when an emergency siren car approaches
  WalkNet::Link wl;
  wl.p = pBehind + dBehind * 18.f + vec3{-dBehind.z, 0, dBehind.x} * -5.f;
  wl.d = norm(vec3{-dBehind.z, 0, dBehind.x});
  wl.len = 10.f;
  wl.nd = -1;
  wl.ph = 0;
  const int amb = cars.spawn(VK_AMBULANCE, pBehind, atan2f(dBehind.z, dBehind.x), VM_SIM);
  assert(amb >= 0);
  cars.v[amb].siren = true;
  cars.v[amb].v = dBehind * 8.f;
  assert(!life.roadClear(wl, 2.2f));
  cars.remove(amb);
  puts("  siren & beacon reactions ok");
}

static void testHornReactions() {
  resetTrafficState();
  const int lane = findLane(DS_MIDTOWN, true, RK_AVENUE);
  assert(lane >= 0);
  const Lane &l = gMap.lane[lane];
  const float sA = l.len * .5f;
  const int ai = placeAgent(lane, sA, VK_SEDAN, .2f, 6.f);
  Traffic::Agent &a = traffic.ag[ai];
  a.foe = -1;
  vec3 pBehind, dBehind;
  traffic.eval(lane, sA - 12.f, pBehind, dBehind);
  const int pc = cars.spawn(VK_SEDAN, pBehind, atan2f(dBehind.z, dBehind.x), VM_SIM);
  assert(pc >= 0);
  cars.v[pc].driver = DR_PLAYER;
  hero.veh = pc;
  hero.mode = PM_CAR;
  hero.p = pBehind;
  hero.yaw = atan2f(dBehind.z, dBehind.x);
  traffic.last = hero.p;

  // Elevated horn (+20 m) must be ignored
  gEvents.now.clear();
  gEvents.last.clear();
  gEvents.push(EV_HORN, pBehind + vec3{0, 20.f, 0}, 1, pc, DR_PLAYER);
  gEvents.flip();
  traffic.step(DT, hero.p);
  assert(a.urged == 0.f);

  // Same-level horn urges polite moving car to change lanes
  gEvents.now.clear();
  gEvents.last.clear();
  gEvents.push(EV_HORN, pBehind, 1, pc, DR_PLAYER);
  gEvents.flip();
  for (int t = 0; t < 10; t++) {
    traffic.step(DT, hero.p);
    gEvents.flip();
  }
  assert(a.plan[0] != lane);

  // Double-parked H_GOODS van wraps up sooner when honked at
  resetTrafficState();
  const int pc2 = cars.spawn(VK_SEDAN, pBehind, atan2f(dBehind.z, dBehind.x), VM_SIM);
  cars.v[pc2].driver = DR_PLAYER;
  hero.veh = pc2;
  hero.p = pBehind;
  hero.yaw = atan2f(dBehind.z, dBehind.x);
  const int vi = placeAgent(lane, sA, VK_VAN, .3f, 0.f);
  Traffic::Agent &va = traffic.ag[vi];
  va.halt = Traffic::H_GOODS;
  va.haltLane = lane;
  va.haltS = sA;
  va.haltT = 40.f;
  gEvents.now.clear();
  gEvents.last.clear();
  gEvents.push(EV_HORN, pBehind, 1, pc2, DR_PLAYER);
  gEvents.flip();
  traffic.step(DT, hero.p);
  assert(va.haltT <= 2.5f);

  // Pedestrian on crosswalk hurries when honked at
  life.net.link.clear();
  WalkNet::Link cross;
  cross.kind = WalkNet::CROSS;
  cross.p = pBehind;
  cross.d = {1, 0, 0};
  cross.len = 10.f;
  life.net.link.push_back(cross);
  Life::Npc &pn = life.npc[0];
  pn = Life::Npc();
  pn.on = true;
  pn.mode = Life::M_WALK;
  pn.link = 0;
  pn.p = pBehind + dBehind * 5.f;
  pn.want = 1.2f;
  pn.hp = 1.f;
  gEvents.now.clear();
  gEvents.last.clear();
  gEvents.push(EV_HORN, pBehind, 1, pc2, DR_PLAYER);
  gEvents.flip();
  life.hear(DT, false);
  assert(pn.want >= 2.5f);
  pn.on = false;
  cars.remove(pc2);
  hero.veh = -1;
  puts("  horn reactions ok");
}

int main() {
  gStory = false;
  gMap.build();
  W.cell.resize(W.GX * W.GZ);
  W.rcell.resize(W.GX * W.GZ);
  traffic.init();
  // Ensure test doesn't choke on uninitialized recd buffers
  recd.ring.resize(Recorder::BYTES);
  recd.tab.resize(Recorder::CAP * Recorder::SLOTS);
  recd.tick_.resize(Recorder::CAP);

  testDistribution();
  testNonManhattanSignals();
  testFootCopObstacle();
  testSirenAndBeaconReactions();
  testHornReactions();
  puts("traffic ok");
  return 0;
}
