// Run with ./tools/run_game_test.sh tools/test_adoption.cpp --dev
#include "src/gridlock.cpp"
#include <cassert>
#include <set>

// Drives a fresh vehicle into the yard with the list given; true if Lorraine takes it.
static bool deliver(std::vector<int> list, int kind, bool law = false) {
  missions.wanted = list;
  hero.p = NJ_YARD;
  const int i = cars.spawn(kind, NJ_YARD, 0, VM_SIM);
  assert(i >= 0);
  hero.veh = i;
  hero.mode = PM_CAR;
  hero.heat = 0;
  cars.v[i].driver = DR_PLAYER;
  cars.v[i].law = law;
  cars.v[i].v = {0, 0, 0};
  missions.yard();
  const bool taken = missions.wanted.size() != list.size();
  hero.veh = -1;
  hero.mode = PM_FOOT;
  cars.remove(i);
  return taken;
}

int main() {
  gStory = false;
  gMap.build();
  W.cell.resize(W.GX * W.GZ);
  W.rcell.resize(W.GX * W.GZ);

  std::set<int> pool, seen;
  for (auto &e : LIST) {
    assert(pool.insert(e.kind).second);
    assert(VEH[e.kind].cls == VC_CAR || VEH[e.kind].cls == VC_MOTO);  // nothing that flies, floats or is pedalled
  }
  for (uint32_t seed = 0; seed < 2000; seed++) {
    Rng q(seed);
    const std::vector<int> l = drawAdoptees(q);
    assert((int)l.size() == LIST_N && std::set<int>(l.begin(), l.end()).size() == l.size());
    int bikes = 0, rare = 0;
    for (int k : l)
      for (auto &e : LIST)
        if (e.kind == k) {
          bikes += e.group == AG_BIKE;
          rare += e.group == AG_RARE;
          seen.insert(k);
        }
    assert(bikes <= 1 && rare <= 1);
  }
  assert(seen == pool);

  missions.done |= 1u << 2;
  for (auto &e : LIST) assert(deliver({e.kind, e.kind == VK_CAB ? VK_BUS : VK_CAB}, e.kind));
  for (int k : {VK_POLICE, VK_AMBULANCE, VK_FIRETRUCK}) assert(deliver({VK_POLICE, VK_CAB}, k));
  assert(deliver({VK_POLICE, VK_CAB}, VK_SUV, true));
  for (int k : {VK_AIRTUG, VK_BUCKET_TRUCK}) assert(!deliver({VK_POLICE, VK_CAB}, k));  // amber lamps are no siren
  assert(deliver({VK_VAN, VK_CAB}, VK_MAILVAN));
  assert(deliver({VK_CAB, VK_BUS}, VK_OLDCAB));
  assert(!deliver({VK_SEDAN, VK_CAB}, VK_COMPACT));

  missions.wanted.clear();
  hero.p = NJ_YARD;
  missions.yard();
  assert((int)missions.wanted.size() == LIST_N);
  puts("adoption ok");
  return 0;
}
