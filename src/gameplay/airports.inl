struct AirTraffic {
  struct Rocket {
    vec3 p, d;
    int owner = -1, ticks = 0;
    long launchTick = -1;
    vec3 launchPos{}, launchDir{};
  };
  Rocket rounds[12]{};
  int launched = 0;

  // Helicopters: one on the pad of each airfield, two on the Midtown Heliport (its third pad is free to land on), one by the carrier's pier.
  static const int HELIS = 5, STANDS = 12 + HELIS;
  struct Pad {
    vec3 p;
    float yaw;
    unsigned col;
  };
  static Pad pad(int i) {
    static const Pad P[HELIS - 2] = {{{-525, CURB, 948}, -.6f, 0x1f4a8a}, {{-548, CURB, 948}, 2.6f, 0xa82a22}, {{-468, CURB, -16}, 2.4f, 0x4c5a40}};
    return i < 2 ? Pad{helipadSpot(i), -PI / 2, i ? 0x1f4a38u : 0x8e1f1cu} : P[i - 2];
  }

  void stands() {
    // 0..5: aircraft bays (3 per airfield), 6..7: carrier deck Viper bays,
    // 8..11: airport ground support vehicles (Fuel Tanker & Follow-Me per airfield).
    // 12..16: helicopters, see pad().
    bool used[STANDS] = {};
    for (auto& c : cars.v)
      if (c.on && c.stand >= 0 && c.stand < STANDS) {
        const bool keepFalling = c.abandoned && !c.wrecked && c.abandonT < 45.f && len(flat(c.p - hero.p)) < 950.f;
        if (c.driver < 0 && !keepFalling && len(flat(c.p - hero.p)) > 260)
          cars.remove(c.id);
        else
          used[c.stand] = true;
      }
    const int types[] = {VK_HUDSON, VK_FALCON, VK_VIPER};
    for (int j = 0; j < STANDS; j++) {
      if (used[j]) continue;
      if (j >= 12) {
        if (missions.cur == Missions::FLIGHT_SCHOOL && (j == 12 || j == 13)) continue;  // keep school helipads free during courses
        const Pad h = pad(j - 12);
        if (len(flat(h.p - hero.p)) > 200) continue;
        const int id = cars.spawn(VK_HELI, h.p, h.yaw, VM_PARKED, rgb(h.col));
        if (id >= 0) cars.v[id].stand = j, cars.v[id].rpm = 0;
        continue;
      }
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

  void impact(vec3 p, vec3 normal, int hitSol, bool fromJet, long launchTick = -1, vec3 launchPos = {}, vec3 approach = {}, int owner = -1,
              bool hitHeli = false) {
    const bool inTun = underground(p) || openCut(p.x, p.z);
    float wy = waterY(p);
    if (!inTun && p.y <= wy + .05f && wy > terrainY(p.x, p.z) - .05f) {
      fx.splash({p.x, wy, p.z}, 2.2f);
      noiseAt(SX_BOOM, p, .8f);
      return;
    }
    if (!inTun) p.y = std::max(p.y, terrainY(p.x, p.z) + .15f);
    const bool hitBuilding = hitSol >= 0 && hitSol < (int)W.sol.size() && ((W.sol[hitSol].bldFlags & 1) != 0);
    moments.noteStrike(launchTick, launchPos, p, approach, owner, fromJet, hitBuilding, hitHeli);
    const float power = fromJet ? 1.6f : 1.4f;
    gDestruct.onRocketHit(p, normal, hitSol, power, fromJet);
    blasts.detonate(p, power, -1, DR_PLAYER, false);
  }

  void launch(vec3 p, vec3 d, int owner) {
    rounds[launched++ % 12] = {p, d, owner, 240, recd.count > 0 ? recd.count - 1 : 0, p, d};
    fx.flash(p, d);
    noiseAt(SX_SHOT, p, 1, .65f);
  }
  void fire(Vehicle& c) {
    if (c.kind == VK_VIPER && !c.wrecked) {
      c.cooldown = std::max(0.f, c.cooldown - DT);
      if (c.in.jump && c.cooldown < .0001f) {
        c.cooldown = .25f;
        vec3 p = c.at({1.7f, 1.24f, c.port ? -3.f : 3.f});
        c.port = !c.port;
        launch(p, c.fwd(), c.id);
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
        vec3 p0 = r.p;
        int hitSol = -1;
        float wd = W.ray(p0, r.d, step, true, &hitSol);
        float d = carsRay(p0, r.d, wd, nullptr, r.owner);
        if (d < wd) hitSol = -1;
        for (auto& n : life.npc)
          if (n.on) {
            vec3 delta = n.p + vec3{0, .9f, 0} - p0;
            float t = clampf(dot(delta, r.d), 0, d);
            if (len(delta - r.d * t) < .85f) d = t;
          }
        for (int k = 0; k < LAW_N; k++)
          if (police.a[k].on) {
            vec3 delta = police.a[k].p + vec3{0, .9f, 0} - p0;
            float t = clampf(dot(delta, r.d), 0, d);
            if (len(delta - r.d * t) < .85f) d = t;
          }
        bool hitHeli = false;
        if (police.heli.on && !police.heli.down) {
          vec3 delta = police.heli.center() - p0;
          float t = clampf(dot(delta, r.d), 0, d);
          if (len(delta - r.d * t) < 3.2f) {
            d = t;
            hitHeli = true;
          }
        }
        // Intersect the rocket segment with terrain/water so diving shots detonate on the surface, never underground —
        // while rockets fired inside the under-river tunnel fly freely through the bores until hitting a solid/car/NPC.
        auto hitsSurface = [](vec3 q) {
          if (underground(q) || openCut(q.x, q.z)) return false;
          return q.y <= std::max(terrainY(q.x, q.z), waterY(q));
        };
        bool hitGround = false;
        float prevT = 0;
        for (int s = 1; s <= 4; s++) {
          float curT = d * (s / 4.f);
          vec3 q = p0 + r.d * curT;
          if (hitsSurface(q)) {
            float lo = prevT, hi = curT;
            for (int it = 0; it < 5; it++) {
              float mid = .5f * (lo + hi);
              vec3 m = p0 + r.d * mid;
              if (hitsSurface(m))
                hi = mid;
              else
                lo = mid;
            }
            d = hi;
            hitGround = true;
            break;
          }
          prevT = curT;
        }
        r.p = p0 + r.d * d;
        if (hitHeli) police.heli.hp = 0;
        if (hitGround || d < step) {
          impact(r.p, hitGround ? vec3{0, 1, 0} : -r.d, hitGround ? -1 : hitSol, r.owner >= 0, r.launchTick, r.launchPos, r.d, r.owner, hitHeli);
          r.ticks = 0;
        } else if (r.ticks % 2 == 0) {
          fx.smoke(r.p, {0, .3f, 0}, .49f, .2f, .72f);
          fx.flash(r.p, r.d);
        }
      }
  }
};
SHARED AirTraffic aviation;
static void launchRocket(vec3 p, vec3 d) {
  aviation.launch(p, d, -1);
}
