struct AirTraffic {
  struct Rocket {
    vec3 p, d;
    int owner = -1, ticks = 0;
  };
  Rocket rounds[12]{};
  int launched = 0;

  void stands() {
    // 0..5: aircraft bays (3 per airfield), 6..7: carrier deck Viper bays,
    // 8..11: airport ground support vehicles (Fuel Tanker & Follow-Me per airfield).
    bool used[12] = {};
    for (auto& c : cars.v)
      if (c.on && c.stand >= 0 && c.stand < 12) {
        if (c.driver < 0 && len(flat(c.p - hero.p)) > 260)
          cars.remove(c.id);
        else
          used[c.stand] = true;
      }
    const int types[] = {VK_HUDSON, VK_FALCON, VK_VIPER};
    for (int j = 0; j < 12; j++) {
      if (used[j]) continue;
      if (j < 8) {
        bool carrier = j >= 6;
        vec3 p = carrier ? carrierStand(j - 6) : aircraftStand(j / 3, j % 3);
        if (len(flat(p - hero.p)) > 200) continue;
        int id = cars.spawn(carrier ? VK_VIPER : types[j % 3], p, carrier ? carrierHeading(j - 6) : -PI / 2);
        if (id >= 0) cars.v[id].stand = j;
      } else {
        int s = j - 8;
        int field = s / 2, slot = s % 2;
        vec3 p = airfieldServiceStand(field, slot);
        if (len(flat(p - hero.p)) > 200) continue;
        int kind = slot == 0 ? VK_FUELTRUCK : VK_AIRTUG;
        float heading = slot == 0 ? -PI / 2 : PI / 2;
        int id = cars.spawn(kind, p, heading, VM_PARKED);
        if (id >= 0) cars.v[id].stand = j;
      }
    }
  }

  void impact(vec3 p) {
    if (p.y <= waterY(p.x, p.z) + .01f) {
      fx.splash(p, 2);
      noiseAt(SX_BOOM, p, .7f);
      return;
    }
    fx.explode(p, 1.3f);
    noiseAt(SX_BOOM, p, 1.2f);
    gEvents.push(EV_EXPLODE, p, 1, -1, DR_PLAYER);
    cars.blast(p, -1, DR_PLAYER);
    for (auto& t : W.tile)
      if (t->state == Tile::LIVE && t->dist(p) < 15)
        for (int j = t->prop0; j < t->prop0 + t->nprop; j++) {
          auto& q = W.props[j];
          if (q.broken || PROPS[q.kind].mass <= 0 || len(q.p - p) > 9) continue;
          vec3 n = norm(q.p - p + vec3{0, .4f, 0});
          topple(j, q.p, -n, 17, n * 9, DR_PLAYER);
        }
  }

  void fire(Vehicle& c) {
    if (c.kind == VK_VIPER && !c.wrecked) {
      c.cooldown = std::max(0.f, c.cooldown - DT);
      if (c.in.jump && c.cooldown < .0001f) {
        c.cooldown = .25f;
        vec3 p = c.at({1.7f, 1.24f, c.port ? -3.f : 3.f});
        c.port = !c.port;
        rounds[launched++ % 12] = {p, c.fwd(), c.id, 240};
        fx.flash(p, c.fwd());
        noiseAt(SX_SHOT, p, 1, .65f);
      }
    }
  }
  void step() {
    stands();
    if (hero.veh >= 0) fire(cars.v[hero.veh]);
    for (auto& r : rounds)
      if (r.ticks > 0) {
        --r.ticks;
        float step = 310 * DT;
        float d = carsRay(r.p, r.d, W.ray(r.p, r.d, step, true), nullptr, r.owner);
        for (auto& n : life.npc)
          if (n.on) {
            vec3 delta = n.p + vec3{0, .9f, 0} - r.p;
            float t = clampf(dot(delta, r.d), 0, d);
            if (len(delta - r.d * t) < .85f) d = t;
          }
        r.p += r.d * d;
        if (d < step || r.p.y <= std::max(terrainY(r.p.x, r.p.z), waterY(r.p.x, r.p.z))) {
          impact(r.p);
          r.ticks = 0;
        } else if (r.ticks % 2 == 0) {
          fx.smoke(r.p, {0, .3f, 0}, .49f, .2f, .72f);
          fx.flash(r.p, r.d);
        }
      }
  }
};
static AirTraffic aviation;
