// Flight School's desk: the list of courses (a Selector), and lining up for one. It opens at the school beside Hangar 2,
// and from the pause menu once a course has been flown.

static const int DESK_PLANES[] = {VK_HUDSON, VK_FALCON, VK_VIPER};

// Why no course can be started just now, or an empty string.
static std::string flightBarred() {
  if (missions.story && missions.cur >= 0) return "Finish or cancel the job you are on first.";
  if (hero.heat > 1) return "Lose the police first.";
  if (hero.dead || hero.busted || hero.mode == PM_RAGDOLL || places.busy()) return "Not right now.";
  return "";
}

// Lines a plane up on the runway and starts course n. Asked for at the school or from the menu, a course starts from the
// same spot, so that times can be compared.
void Missions::flyCourse(int n, int kind) {
  quit("");  // whatever side job was on
  failT = 0;
  if (!places.dipDo) places.dipT = -1;  // the tail of an earlier fade would swallow this one
  places.dip([this, n, kind] {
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
      if (old.s().cls == VC_AIRCRAFT) {  // it comes along: the same plane, mended
        if (old.kind == kind) col = old.col;
        cars.remove(old.id);
      }
    }
    W.stream(p, {0, 0, 0}, true);
    player.toFoot(onLand(p + vec3{12, 0, 0}), yaw);
    sideBegin(FLIGHT_SCHOOL, n);
    Vehicle *c = need(0, kind, p, yaw, col);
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
  s.optionName = "PLANE";
  const Vehicle *in = missions.mine();
  int i = 0;
  for (int kind : DESK_PLANES) {
    if (in && in->kind == kind) s.option = i;
    s.options.push_back(VEH[kind].name);
    i++;
  }
  const std::string barred = flightBarred();
  for (int n = 0; n < FLIGHT_N; n++) {
    const FlightDef &d = FLIGHTS[n];
    const bool passed = missions.flights >> n & 1, gold = missions.flightGold >> n & 1;
    const float best = missions.flightBest[n];
    Selector::Row r;
    r.id = n;
    r.name = d.name;
    r.tag = fmt("%s  $%s", d.startField ? "PALISADE" : "HUDSON", commas(passed ? d.pay / 3 : d.pay).c_str());  // what a pass pays now
    r.brief = d.brief;
    r.medal = gold ? Selector::GOLD : passed ? Selector::DONE : Selector::NOT_DONE;
    // rounded up, so that a time just over the gold one never reads the same as it
    r.best = best > 0 ? fmt("%.1f s", ceilf(best * 10 - .001f) / 10) : passed ? "--" : "";
    r.target = fmt("%.0f s", d.goldTime);
    r.locked = !barred.empty() ? barred
               : passed || atField == d.startField || missions.lastFlight == n
                   ? ""
                   : std::string("Fly it first: taxi a plane to Flight School at ") + (d.startField ? "Palisade Airfield." : "Hudson Municipal.");
    s.rows.push_back(r);
  }
  // the course just flown if it still wants a gold, else the first one here that does
  int from = 0;
  if (atField >= 0) from = atTier * 4 + atField * 2;
  if (missions.lastFlight >= 0 && (atField < 0 || FLIGHTS[missions.lastFlight].startField == atField)) from = missions.lastFlight;
  s.seek(from);
  s.start = [](int n, int plane) { missions.flyCourse(n, DESK_PLANES[plane]); };
  return s;
}
