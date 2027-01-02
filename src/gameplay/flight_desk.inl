// Flight School's desk: the list of courses (a Selector), and lining up for one. It opens at the school beside Hangar 2,
// and from the pause menu once a course has been flown.

// Why no course can be started just now, or an empty string.
static std::string flightBarred() {
  if (missions.story && missions.cur >= 0) return "Finish or cancel the job you are on first.";
  if (hero.heat > 1) return "Lose the police first.";
  if (hero.dead || hero.busted || hero.mode == PM_RAGDOLL || places.busy()) return "Not right now.";
  return "";
}

// Lines the course's aircraft up on the runway (or helipad for helicopters) and starts course n.
// Asked for at the school or from the menu, a course starts from the same spot, so that times can be compared.
inline void Missions::flyCourse(int n) {
  quit("");  // whatever side job was on
  failT = 0;
  if (!places.dipDo) places.dipT = -1;  // the tail of an earlier fade would swallow this one
  places.dip([this, n] {
    if (hero.dead || hero.busted) return;
    const FlightDef &d = FLIGHTS[n];
    const bool heli = d.plane == VK_HELI;
    const vec3 p = heli ? helipadSpot(d.startField) : AIRFIELD[d.startField];
    const float yaw = heli ? atan2f(d.rings[0].z - p.z, d.rings[0].x - p.x) : (d.rings[0].z > p.z ? PI / 2 : -PI / 2);
    if (hero.mode == PM_ENTER) player.stopEnter();
    vec3 col{-1, 0, 0};
    if (hero.veh >= 0) {
      Vehicle &old = cars.v[hero.veh];
      old.driver = DR_NONE;
      old.in = VehCtl();
      if (old.s().cls == VC_AIRCRAFT) {  // it is taken away; one of the right kind comes along, mended
        if (old.kind == d.plane) col = old.col;
        cars.remove(old.id);
      }
    }
    W.stream(p, {0, 0, 0}, true);
    player.toFoot(onLand(p + vec3{heli ? (d.startField ? -8.f : 8.f) : 12.f, 0, 0}), yaw);
    sideBegin(FLIGHT_SCHOOL, n);
    Vehicle *c = need(0, d.plane, p, yaw, col);
    if (!c) {
      quit(heli ? "HELIPAD BUSY" : "RUNWAY BUSY");
      return;
    }
    if (heli) c->rpm = 6000.f;  // rotor spun up and ready for immediate liftoff on the school pad
    player.enter(c->id);
    mcam.yaw = cam.yaw = yaw;
    hero.hp = 1;
    hero.heat = 0;
    police.clear();
    flights.lastFlight = n;
  });
}

// atField: the airfield the player is standing at, or -1 when the list was opened from the menu. There any course of
// that field can be started; elsewhere only one he has flown before.
// Courses are grouped by airfield (the current airfield first) and ordered from Very Easy to Expert.
static Selector flightSelector(int atField = -1) {
  Selector s;
  s.title = "FLIGHT SCHOOL";
  s.verb = "FLY";
  const std::string barred = flightBarred();
  std::vector<int> order;
  order.reserve(FLIGHT_N);
  const int firstField = atField == 1 ? 1 : 0;
  for (int pass = 0; pass < 2; pass++) {
    const int field = pass == 0 ? firstField : 1 - firstField;
    for (int tier = 0; tier <= 4; tier++)
      for (int n = 0; n < FLIGHT_N; n++)
        if (FLIGHTS[n].startField == field && FLIGHTS[n].tier == tier) order.push_back(n);
  }
  for (int n : order) {
    const FlightDef &d = FLIGHTS[n];
    const bool passed = flights.done >> n & 1, gold = flights.gold >> n & 1;
    const float best = flights.best[n];
    Selector::Row r;
    r.id = n;
    r.name = d.name;
    r.tag = fmt("%s  %s  %s  $%s", d.startField ? "PAL" : "HUD", flightTierName(d.tier), VEH[d.plane].name,
                commas(passed ? d.pay / 3 : d.pay).c_str());
    r.brief = d.brief;
    r.medal = gold ? Selector::GOLD : passed ? Selector::DONE : Selector::NOT_DONE;
    // rounded up, so that a time just over the gold one never reads the same as it
    r.best = best > 0 ? fmt("%.1f s", ceilf(best * 10 - .001f) / 10) : passed ? "--" : "";
    r.target = fmt("%.0f s", d.goldTime);
    r.locked = !barred.empty() ? barred
               : passed || atField == d.startField || flights.lastFlight == n
                   ? ""
                   : std::string("Fly it first: visit Flight School at ") + (d.startField ? "Palisade Airfield." : "Hudson Municipal.");
    s.rows.push_back(r);
  }
  // the course just flown if it still wants a gold, else the first one here that does
  int from = 0;
  if (flights.lastFlight >= 0 && (atField < 0 || FLIGHTS[flights.lastFlight].startField == atField)) {
    for (int i = 0; i < (int)s.rows.size(); i++)
      if (s.rows[i].id == flights.lastFlight) {
        from = i;
        break;
      }
  }
  s.seek(from);
  s.start = [](int n) { missions.flyCourse(n); };
  return s;
}
