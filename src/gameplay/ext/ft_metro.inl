// ============================================================================
//  17h. TAKING THE METRO
//       The fare at the turnstile, a seat on a bench, and the next stop at
//       once for whoever is in a hurry. The trains are in metro.cpp, the
//       other passengers in metro_people.cpp.
// ============================================================================
struct MetroRiderSaved {
  int rides = 0;       // left on the card
  int trips = 0;       // stations arrived at by train
  uint64_t stops = 0;  // where he has been: a bit for each row of metro::stopDefs()
  template <class V>
  void each(V &v) {
    v.num("metro_rides", rides, 0, 999);
    v.num("metro_trips", trips, 0, 1000000);
    v.set("metro_stops", stops, 64);
  }
  void mend() {}
};
struct MetroRider : Feature, MetroRiderSaved {
  using Saved = MetroRiderSaved;
  static constexpr int CARD_RIDES = 2, CARD_PRICE = 3;  // $1.50 a ride
  static constexpr unsigned COL = 0xe8b62c;
  float was = 1e9f;    // how far he was from the middle of the hall
  bool came = false;   // by train, and the doors have not opened yet
  float seen = 0;      // seconds until a transit cop can notice him again
  Rng r{150};

  void loaded() { was = 1e9f, came = false, seen = 0; }
  void step(float dt, bool able, bool) {
    seen -= dt;
    if (hero.p.y > -3) {
      was = 1e9f;
      return;
    }
    const metro::Space *q = metro::room(hero.p + vec3{0, .8f, 0});  // from the floor of the hall the platform below is as near
    if (!q) return;
    if (q->stop >= 0) {
      if (!(stops >> q->stop & 1) && metro::stopDefs()[q->stop].flags & metro::ST_CLOSED && q->kind == metro::SP_PLATFORM) {
        places.pay(500, "A station that is on no map");
        gDash.say(fmt("%s, CLOSED 1948", metro::stopDefs()[q->stop].name), "No stairs lead here any more. Somebody has swept the platform", 0xd8c99a, 5);
        stops |= 1ull << q->stop;
      } else if (!(metro::stopDefs()[q->stop].flags & metro::ST_CLOSED))
        stops |= 1ull << q->stop;
    }
    fare(*q);
    ride();
    if (able) seat();
  }
  // ---- the turnstiles
  void fare(const metro::Space &q) {
    float s, o;
    if (fabsf(hero.p.y - metro::MEZZ_Y) > 1.6f || metro::lineDefs()[q.line].form == metro::WALK || !metro::map().locate(q.line, hero.p.x, hero.p.z, s, o)) {
      was = 1e9f;
      return;
    }
    const float now = fabsf(o), before = was, high = hero.p.y - metro::MEZZ_Y;  // all halls are at one height
    was = now;
    if (now > metro::FARE_O && now < metro::FARE_O + 1.6f && rides == 0)
      hint(hero.cash >= CARD_PRICE ? fmt("Card for %d rides: $%d, at the turnstile", CARD_RIDES, CARD_PRICE) : std::string("No money for the fare. You could jump it"));
    if (hero.dead || before < metro::FARE_O || now >= metro::FARE_O || before - now > .6f) return;
    const bool jumped = high > .25f || hero.mode == PM_RAGDOLL;
    if (!jumped && rides == 0 && hero.cash >= CARD_PRICE && places.spend(CARD_PRICE)) rides = CARD_RIDES;
    if (!jumped && rides > 0) {
      rides--;
      snd.play(SX_CLICK, .5f, 0, 1.6f);
      gDash.hint(rides == 1 ? std::string("GO. 1 ride left on the card") : fmt("GO. %d rides left on the card", rides), 2.5f);
      return;
    }
    if (hero.mode == PM_RAGDOLL) return;
    if (police.fareBeaten()) {
      gDash.say("FARE BEATING", "The transit police saw that", 0xd8352a, 3);
    } else if (seen <= 0 && r.chance(.2f)) {
      seen = 60;
      police.raise(1, 1);
      gDash.say("FARE BEATING", "Somebody in a booth picked up a phone", 0xd8352a, 3);
    } else
      gDash.hint("You jumped the turnstile", 2);
  }
  // ---- aboard
  void ride() {
    const int i = metroTrains.aboard;
    if (i < 0) {
      came = false;
      return;
    }
    const Metro::Run::At &a = metroTrains.train[i].now;
    if (!a.stands) came = true;
    else if (came && a.here >= 0) {
      came = false;
      trips++;
      stops |= 1ull << a.here;
    }
    if (a.stands || a.togo < 12 || places.busy()) return;
    if (a.togo < 1e8f && fabsf(a.v) > 4) hint("T: skip to the next stop");
    if (gKeys.retry) {
      gKeys.retry = false;
      places.dip([] { metroTrains.skip(); });
    }
  }
  // ---- a seat
  static bool bench(vec3 &p, float &yaw) {  // on a platform: its two long edges are rails to grind on
    float best = .75f;
    for (int i : W.railList(hero.p, 2)) {
      const Rail &a = W.rails[i];
      if (!a.name || strcmp(a.name, "Platform Bench") || fabsf(a.p[0].y - hero.p.y) > .8f) continue;
      const vec3 d = a.p[1] - a.p[0], u = norm(flat(d));
      const float L = len(flat(d)), t = clampf(dot(hero.p - a.p[0], u), .35f, L - .35f);
      const vec3 on = a.p[0] + u * t, h = flat(hero.p - on);
      if (len(h) >= best) continue;
      best = len(h);
      const vec3 n = norm(h - u * dot(h, u));
      p = on - n * .24f;
      yaw = atan2f(n.z, n.x);
    }
    return best < .75f;
  }
  void seat() {
    if (hero.mode != PM_FOOT || player.act != Player::A_MOVE || !player.ground || len(player.hv) > 2.5f || player.aiming) return;
    vec3 p;
    float yaw = 0, best = .95f;
    bool found = false;
    if (const int i = metroTrains.aboard, c = metroTrains.aboardCar; i >= 0) {
      const CarPose &car = metroTrains.train[i].car[c];
      const auto &v = TrainPlan::spots();
      for (size_t k = 0; k < v.size(); k++) {
        if (!v[k].seat || !metroTrains.bench(i * Metro::CARS + c, v[k])) continue;
        const vec3 w = car.world(v[k].p);
        if (const float L = len(flat(w - hero.p)); L < best && !metroPeople.taken(i, c, (int)k)) best = L, p = w, yaw = car.yaw + v[k].yaw, found = true;
      }
    } else
      found = bench(p, yaw);
    if (!found) return;
    hint("E: sit down");
    if (gKeys.act) {
      gKeys.act = false;
      player.sit(p, yaw);
    }
  }
  static void hint(const std::string &s) {  // not over something that is being said
    if (gDash.tipT <= .25f || gDash.tip == s) gDash.hint(s, .2f);
  }
  std::vector<FeatureStat> stats() const {
    int n = 0, all = 0;
    uint64_t open = 0;
    for (const Metro::Run &q : metroTrains.run)
      for (int s : q.stop) open |= 1ull << s;
    all = __builtin_popcountll(open), n = __builtin_popcountll(open & stops);
    return {{"Metro stations", fmt("%d / %d", n, all), all ? (float)n / all : 0.f, COL}, {"Metro rides", fmt("%d", trips), -1, COL}};
  }
};
SHARED MetroRider metroRider;
