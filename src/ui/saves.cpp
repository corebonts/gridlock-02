// What goes into a save and what comes out of it. The file format is in saves.inl.
#include "game.h"

// ---- between the running game and the file ------------------------------------
// take() reads everything SaveData knows out of the modules, apply() puts it back: he stands outside home, healthy and unknown to the police, and the phone is
// about to ring. What a job was in the middle of is not kept.
void Saves::keep(SaveData &d) const {
  d.music = snd.music;
  d.shake = front.shake;
  d.invert = front.invert;
  d.gain = front.gain;
  d.sky = front.sky;
  d.showFps = front.showFps;
  d.fpsLimit = front.fpsLimit;
  d.compass3d = front.compass3d;
  d.mute = ears.mute;
  d.view[0] = cam.mode;
  d.view[1] = mcam.mode;
}
void Saves::options() const {
  const SaveData &d = held;
  snd.music = d.music;
  front.shake = d.shake;
  front.invert = d.invert;
  front.gain = d.gain;
  front.sky = d.sky;
  front.showFps = d.showFps;
  front.fpsLimit = d.fpsLimit;
  front.compass3d = d.compass3d;
  ears.mute = d.mute;
  cam.mode = d.view[0];
  mcam.mode = d.view[1];
  front.startHour = d.hour;
  hud.seeded = false;
}
void Saves::anew() {
  player.look = skaterLook();
  Features::apply(SaveData());
  if (front.startHour == held.hour) front.startHour = SaveData().hour;
  start(false);
}
std::array<long, 12> Saves::marks() const {
  long w = 0, times = 0;
  for (float q : missions.flightBest) times += (long)(q * 100);
  for (int k : missions.wanted) w |= 1L << k;
  return {(long)missions.done,
          missions.bought,
          (long)missions.owns.size(),
          (long)missions.beaten,
          (long)missions.raced,
          (long)(missions.best * 100),
          w,
          places.jumps,
          (long)Features::mark(),
          places.spent,
          (long)(missions.flights | (uint64_t)missions.flightGold << 32),
          times};
}
SaveData Saves::take() const {
  SaveData d;
  keep(d);
  const Missions &M = missions;
  const Tally &q = front.tally;
  d.jobs = M.done;
  d.outfit = player.look.outfit;
  d.cash = hero.cash;
  d.weapon = hero.weapon;
  d.armor = hero.armor;
  d.guns = 0;
  for (int i = 0; i < WP_N; i++) {
    d.guns |= (uint64_t)hero.has[i] << i;
    d.ammo[i] = hero.ammo[i];
  }
  d.rides = M.owns;
  d.pick = (int)M.pick;
  d.bought = M.bought;
  d.gone = M.giftGone;
  d.asked = M.pitched;
  for (int k : M.wanted) d.list |= 1ull << k;
  d.races = M.raced;
  d.spots = M.beaten;
  d.flights = M.flights;
  d.flightGold = M.flightGold;
  std::copy(M.flightBest, M.flightBest + 32, d.flightBest);
  d.airJobs = M.airJobs;
  d.lap = M.best;
  for (int i = 0; i < JUMP_N; i++) d.jumps |= (uint64_t)places.jump[i] << i;
  d.score = sk8.score;
  d.combo = sk8.best;
  d.skated = sk8.spots;
  d.hour = replay.on && hour >= 0 ? hour : gEnv.hour;
  d.secs = q.secs;
  std::copy(q.way, q.way + 4, d.way);
  d.earned = q.earned;
  d.spent = places.spent;
  d.damage = q.damage;
  d.stolen = q.stolen;
  d.crashes = q.crashes;
  d.wrecks = q.wrecks;
  d.demolished = q.demolished;
  d.busts = q.busts;
  d.wipes = q.wipes;
  d.air = q.air;
  d.top = q.top;
  for (int i = 0; i < Hud::L_N; i++) {
    d.known |= (uint64_t)hud.book[i].done << i;
    d.told[i] = hud.book[i].told;
  }
  d.coach[0] = hud.hint;
  d.coach[1] = (int)hud.did;
  d.coach[2] = (int)std::min(99.f, hud.prompts);
  d.pinned = gDash.pinOn;
  d.pin[0] = gDash.pin.x;
  d.pin[1] = gDash.pin.z;
  Features::take(d);
  for (int i = 0; i < 32; i++) d.rideMods[i] = i < (int)M.ownMods.size() ? (int)M.ownMods[i] : 0;
  d.mend();
  return d;
}
void Saves::apply(const SaveData &d) {
  Missions &M = missions;
  if (hero.mode == PM_ENTER) player.stopEnter();
  if (hero.veh >= 0) {
    cars.v[hero.veh].driver = DR_NONE;
    cars.v[hero.veh].in = VehCtl();
  }
  M.clean();
  M.cur = -1;
  M.story = M.rerun = M.face = M.fresh = M.enter = false;
  M.after = nullptr;
  M.failed = M.againCourse = M.save.m = -1;
  M.failT = M.restT = 0;
  M.call.clear();
  M.callT = 2.5f;
  M.awake = 0;
  M.roll = -1;
  M.dawn = 24;
  for (auto &a : M.act) a.on = false;
  for (auto &a : M.host) a.on = false;
  M.race = Race();
  M.done = M.told = (uint32_t)d.jobs;
  M.bought = d.bought;
  M.pitched = d.asked;
  M.raced = (uint32_t)d.races;
  M.beaten = (uint32_t)d.spots;
  player.look = skaterLook(d.outfit);
  M.flights = (uint32_t)d.flights;
  M.flightGold = (uint32_t)d.flightGold;
  std::copy(d.flightBest, d.flightBest + 32, M.flightBest);
  M.lastFlight = M.desk = -1;
  M.airJobs = d.airJobs;
  M.best = d.lap;
  M.wanted.clear();
  for (auto &q : LIST)
    if (d.list >> q.kind & 1) M.wanted.push_back(q.kind);
  if (M.gift.i >= 0 && cars.v[M.gift.i].on && cars.v[M.gift.i].gen == M.gift.gen) cars.remove(M.gift.i);
  M.gift = Missions::Slot();
  if (M.delivered.i >= 0 && cars.v[M.delivered.i].on && cars.v[M.delivered.i].gen == M.delivered.gen) cars.remove(M.delivered.i);
  M.delivered = Missions::Slot();
  M.owns = d.rides;
  M.ownMods.assign(d.rides.size(), 0);
  for (size_t i = 0; i < d.rides.size() && i < 32; i++) M.ownMods[i] = (uint16_t)d.rideMods[i];
  M.pick = d.rides.empty() ? 0 : (size_t)d.pick;
  M.garage = d.rides.empty() ? (int)VK_SPORT : d.rides[M.pick].first;
  M.garageCol = d.rides.empty() ? 0xd8201a : d.rides[M.pick].second;
  M.garageMod = d.rides.empty() ? (uint16_t)0 : M.ownMods[M.pick];
  M.giftGone = d.gone && d.rides.empty();
  Features::apply(d);
  places.jumps = places.rage = 0;
  for (int i = 0; i < JUMP_N; i++) places.jumps += places.jump[i] = d.jumps >> i & 1;
  for (float &b : places.back) b = 0;
  places.coins.clear();
  places.spray = -1;
  places.resetJump();
  places.tuneOpen = false;
  places.tuneBooth = -1;
  places.tuneSel = 0;
  places.tuneMsg.clear();
  places.tuneMsgT = 0;
  places.dipT = -1;
  places.dipDo = nullptr;
  places.freebie = false;
  places.rageT = 0;
  places.rageSum = 0;
  places.spent = d.spent;
  gDestruct.pendingDamage = 0;
  gDestruct.pendingBuildings = 0;
  police.clear();
  hero.dead = hero.busted = false;
  hero.deadT = hero.heat = hero.aim = 0;
  hero.hp = hero.stamina = 1;
  hero.cash = d.cash;
  hero.armor = d.armor;
  hero.weapon = d.weapon;
  for (int i = 0; i < WP_N; i++) {
    hero.has[i] = d.guns >> i & 1;
    hero.ammo[i] = d.ammo[i];
  }
  sk8.cb = Combo();
  sk8.score = d.score;
  sk8.best = d.combo;
  sk8.spots = d.skated;
  sk8.recent.clear();
  gEnv.hour = d.hour;
  Tally &q = front.tally;
  q = Tally();
  q.secs = d.secs;
  std::copy(d.way, d.way + 4, q.way);
  q.earned = d.earned;
  q.cashWas = d.cash;
  q.damage = d.damage;
  q.stolen = d.stolen;
  q.crashes = d.crashes;
  q.wrecks = d.wrecks;
  q.demolished = d.demolished;
  q.busts = d.busts;
  q.wipes = d.wipes;
  q.air = d.air;
  q.top = d.top;
  gDash.big.clear();
  gDash.line.clear();
  gDash.bigT = gDash.lineT = gDash.tipT = 0;
  gDash.pinOn = d.pinned;
  gDash.pin = {d.pin[0], 0, d.pin[1]};
  for (int i = 0; i < Hud::L_N; i++) {
    hud.book[i].done = d.known >> i & 1;
    hud.book[i].told = d.told[i];
    hud.book[i].at = -999;
  }
  hud.lesson = -1;
  hud.hint = d.coach[0];
  hud.did = (unsigned)d.coach[1];
  hud.prompts = d.coach[2];
  hud.hintT = hud.hintDone = 0;
  hud.cash = hud.cashFrom = (double)d.cash;
  hud.gain = 0;
  hud.shown = (double)d.score;
  hud.weapWas = d.weapon;
  hud.starsWas = 0;
  hud.seeded = false;
  const auto &home = HOMES[homes.lastHome];
  const vec3 p = home.arrival();
  W.stream(p, {0, 0, 0}, true);
  player.fadeT = 0;
  player.toFoot(Player::freeNear(onLand(p), p.y + .5f), homes.lastHome ? home.yaw : 0.f);
  player.board = true;
  mcam.yaw = cam.yaw = hero.yaw;
}
