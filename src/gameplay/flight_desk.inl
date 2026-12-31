// Flight School's desk: the list of courses (a Selector), and lining up for one. It opens at the school beside Hangar 2,
// and from the pause menu once a course has been flown.

// Why no course can be started just now, or an empty string.
static std::string flightBarred() {
  if (missions.story && missions.cur >= 0) return "Finish or cancel the job you are on first.";
  if (hero.heat > 1) return "Lose the police first.";
  if (hero.dead || hero.busted || hero.mode == PM_RAGDOLL || places.busy()) return "Not right now.";
  return "";
}

// Lines the course's plane up on the runway and starts course n. Asked for at the school or from the menu, a course starts from the
// same spot, so that times can be compared.
inline void Missions::flyCourse(int n) {
  quit("");  // whatever side job was on
  failT = 0;
  if (!places.dipDo) places.dipT = -1;  // the tail of an earlier fade would swallow this one
  places.dip([this, n] {
    if (hero.dead || hero.busted) return;
    const FlightDef &d = FLIGHTS[n];
    const vec3 p = AIRFIELD[d.startField];
    const float yaw = d.rings[0].z > p.z ? PI / 2 : -PI / 2;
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
    player.toFoot(onLand(p + vec3{12, 0, 0}), yaw);
    sideBegin(FLIGHT_SCHOOL, n);
    Vehicle *c = need(0, d.plane, p, yaw, col);
    if (!c) {
      quit("RUNWAY BUSY");
      return;
    }
    player.enter(c->id);
    mcam.yaw = cam.yaw = yaw;
    hero.hp = 1;
    hero.heat = 0;
    police.clear();
    lastFlight = n;
  });
}

// atField, atTier: the school the player is standing at, or -1 when the list was opened from the menu. There any course of
// that field can be started; elsewhere only one he has flown before.
static Selector flightSelector(int atField = -1, int atTier = 0) {
  Selector s;
  s.title = "FLIGHT SCHOOL";
  s.verb = "FLY";
  const std::string barred = flightBarred();
  for (int n = 0; n < FLIGHT_N; n++) {
    const FlightDef &d = FLIGHTS[n];
    const bool passed = missions.flights >> n & 1, gold = missions.flightGold >> n & 1;
    const float best = missions.flightBest[n];
    Selector::Row r;
    r.id = n;
    r.name = d.name;
    r.tag = fmt("%s  $%s", VEH[d.plane].name, commas(passed ? d.pay / 3 : d.pay).c_str());  // the plane, and what a pass pays now
    r.brief = d.brief;
    r.medal = gold ? Selector::GOLD : passed ? Selector::DONE : Selector::NOT_DONE;
    // rounded up, so that a time just over the gold one never reads the same as it
    r.best = best > 0 ? fmt("%.1f s", ceilf(best * 10 - .001f) / 10) : passed ? "--" : "";
    r.target = fmt("%.0f s", d.goldTime);
    r.locked = !barred.empty() ? barred
               : passed || atField == d.startField || missions.lastFlight == n
                   ? ""
                   : std::string("Fly it first: visit Flight School at ") + (d.startField ? "Palisade Airfield." : "Hudson Municipal.");
    s.rows.push_back(r);
  }
  // the course just flown if it still wants a gold, else the first one here that does
  int from = 0;
  if (atField >= 0) from = atTier * 4 + atField * 2;
  if (missions.lastFlight >= 0 && (atField < 0 || FLIGHTS[missions.lastFlight].startField == atField)) from = missions.lastFlight;
  s.seek(from);
  s.start = [](int n) { missions.flyCourse(n); };
  return s;
}
