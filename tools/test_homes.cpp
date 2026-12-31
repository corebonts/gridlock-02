// Run with ./tools/run_game_test.sh tools/test_homes.cpp --dev
#include "src/gridlock.cpp"
#include <cassert>

static void visit(int i, bool press = true) {
  hero.p = HOMES[i].p;
  gKeys.act = press;
  gDash.blips.clear();
  homes.step(0, true, true);
  assert(!gKeys.act);
  assert(gDash.blips[i].icon == (homes.owns(i) ? BI_HOME : BI_FOR_SALE));
}

// Fast travel also lists fixed places, so only the homes among them are counted.
static int homeDests() {
  int n = 0;
  for (const auto &d : Chart::travelDests()) n += d.home;
  return n;
}

int main() {
  gMap.build();
  W.cell.resize(W.GX * W.GZ);
  W.rcell.resize(W.GX * W.GZ);
  assert(homeDests() == 1);
  hero.cash = 0;
  visit(1);
  assert(homes.offer == -1);
  hero.cash = 100000;
  hero.heat = 1;
  visit(1);
  assert(homes.offer == -1);
  hero.heat = 0;
  visit(1);
  visit(0, false);
  assert(homes.offer == -1);
  visit(1);
  places.clock += 6;
  visit(1);
  assert(!homes.deeds);
  visit(0, false);

  long total = 0;
  for (int i = 1; i < HOME_N; ++i) {
    visit(i);
    assert(!homes.owns(i));
    visit(i);
    // The purchase starts a showcase of the house, which takes the input until it ends.
    assert(homes.touring() && homes.tourHome == i);
    homes.early(Homes::TOUR_DUR);
    assert(!homes.touring());
    total += HOMES[i].price;
    assert(homes.owns(i) && places.spent == total && hero.cash == 100000 - total);
    assert(homeDests() == i + 1);
  }
  gEnv.hour = 22;
  hero.hp = .3f;
  visit(3);
  assert(homes.menuHome == 3);  // E opens the safe house menu; sleeping is one of its choices
  homes.sleepAt(3);
  assert(places.dipDo);
  places.dipDo();
  assert(homes.lastHome == 3 && hero.hp == 1 && gEnv.hour == 4 && places.spent == total);
  SaveData loaded, old, bad;
  assert(Saves::parse(Saves::text(saves.take()), loaded));
  assert(loaded.homes.deeds == homes.deeds && loaded.homes.lastHome == 3);
  assert(Saves::parse("jobs 0\ncash 20\nseconds 2\nend\n", old));
  assert(!old.homes.deeds && !old.homes.lastHome);
  assert(Saves::parse("jobs 0\ncash 20\nhomes 1 98\nlast_home 3\nend\n", bad));
  assert(bad.homes.deeds == 2 && bad.homes.lastHome == 0);
  puts("Home purchases, travel, sleep and saves passed.");
  return 0;
}
