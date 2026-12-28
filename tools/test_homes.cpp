// Run with ./tools/run_game_test.sh tools/test_homes.cpp --dev
#include "src/gridlock.cpp"
#include <cassert>

static void visit(int i, bool press = true) {
  hero.p = HOMES[i].p;
  gKeys.act = press;
  gDash.blips.clear();
  places.homesStep(true);
  assert(!gKeys.act);
  assert(gDash.blips[i].icon == (places.ownsHome(i) ? BI_HOME : BI_FOR_SALE));
}

int main() {
  gMap.build();
  W.cell.resize(W.GX * W.GZ);
  W.rcell.resize(W.GX * W.GZ);
  assert(Chart::travelDests().size() == 1);
  hero.cash = 0;
  visit(1);
  assert(places.offer == -1);
  hero.cash = 100000;
  hero.heat = 1;
  visit(1);
  assert(places.offer == -1);
  hero.heat = 0;
  visit(1);
  visit(0, false);
  assert(places.offer == -1);
  visit(1);
  places.clock += 6;
  visit(1);
  assert(!places.deeds);
  visit(0, false);

  long total = 0;
  for (int i = 1; i < HOME_N; ++i) {
    visit(i);
    assert(!places.ownsHome(i));
    visit(i);
    total += HOMES[i].price;
    assert(places.ownsHome(i) && places.spent == total && hero.cash == 100000 - total);
    assert(Chart::travelDests().size() == size_t(i + 1));
  }
  gEnv.hour = 22;
  hero.hp = .3f;
  visit(3);
  assert(places.dipDo);
  places.dipDo();
  assert(places.lastHome == 3 && hero.hp == 1 && gEnv.hour == 4 && places.spent == total);
  SaveData loaded, old, bad;
  assert(Saves::parse(Saves::text(saves.take()), loaded));
  assert(loaded.deeds == places.deeds && loaded.lastHome == 3);
  assert(Saves::parse("jobs 0\ncash 20\nseconds 2\nend\n", old));
  assert(!old.deeds && !old.lastHome);
  assert(Saves::parse("jobs 0\ncash 20\nhomes 1 98\nlast_home 3\nend\n", bad));
  assert(bad.deeds == 2 && bad.lastHome == 0);
  puts("Home purchases, travel, sleep and saves passed.");
}
