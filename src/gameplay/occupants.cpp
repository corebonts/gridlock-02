#include "game.h"
// People in vehicles and the bullets that find them. What they are is in occupants.inl.

namespace Occupants {
static uint32_t lot(uint32_t gen) { return (gen * 2654435761u) >> 8; }  // the same draw as the one vehicles are dressed with
uint16_t seats(const VehS &o) {
  if (o.kind < 0 || (o.driver < 0 && !(o.dead & 1))) return 0;
  const uint32_t id = lot(o.gen);
  uint16_t m = 1;
  if (VEH[o.kind].cls != VC_CAR) return m;
  if (o.mate == 1 || o.dead & 2 || (o.mate < 0 && o.kind == VK_POLICE && id >> 5 & 1)) m |= 2;
  if (isTaxiKind(o.kind) && o.driver != DR_PLAYER && !(o.lights & VL_TAXI)) m |= 4;
  if (o.kind == VK_BUS) m |= (uint16_t)((id & 0x3fff) << 2);
  return m;
}
vec3 fareSeat(const VehS &o) { return {-.84f, .60f, lot(o.gen) >> 6 & 1 ? .40f : -.40f}; }
vec3 busSeat(int q) {
  const bool back = q > 9;
  return {back ? -3.95f - .75f * (q & 1) : 3.0f - .80f * (q / 2), back ? 1.38f : 1.0f, (q & 1 ? .74f : -.74f) + (q % 3 - 1) * .2f};
}

static VehS view(const Vehicle &c) {
  VehS o;
  o.p = c.p;
  o.q = c.q;
  o.col = c.col;
  o.steer = c.steer;
  o.lean = c.lean;
  o.kind = (int16_t)c.kind;
  o.dent = (int16_t)c.dent;
  o.gen = c.gen;
  o.lights = c.lights;
  o.driver = (int8_t)c.driver;
  o.dead = c.dead;
  o.deadKind = c.deadKind;
  o.mate = c.mate;
  if (isBikeKind(c.kind)) bikeWrite(c, o);
  return o;
}
static int squadOf(const Vehicle &c) {
  for (int i = 0; i < Police::UNITS; i++)
    if (police.u[i].on && police.u[i].car == c.id && police.u[i].gen == c.gen) return i;
  return -1;
}
// Not the player's own, not a wreck, and not one that a job or a race drives by its script: those must stay alive to play their part.
static bool exposed(const Vehicle &c) {
  if (!c.on || c.wrecked || c.s().cls == VC_AIRCRAFT || (hero.veh == c.id && hero.mode != PM_FOOT)) return false;
  if (c.driver == DR_PLAYER || c.driver == DR_RACER) return false;
  return !c.mission || squadOf(c) >= 0;
}
static Look lookOf(const Vehicle &c) { return c.s().cls == VC_CAR ? CarArt::crewLook(c.gen, c.dead & 1 ? c.deadKind : c.driver) : driverLook(view(c)); }

// Head and chest of whoever is in that seat, world.
static void body(const Vehicle &c, const VehS &o, int seat, vec3 &head, vec3 &chest) {
  if (seat < 2) {
    const Look l = lookOf(c);
    const Skel k = c.s().cls != VC_CAR ? riderSkel(o, l, 0) : seat ? passengerSkel(o, l, 1) : driverSkel(o);
    head = k.j[J_HEAD];
    chest = k.j[J_CHEST];
    return;
  }
  const vec3 s = c.kind == VK_BUS ? busSeat(seat - 2) : fareSeat(o);
  head = c.at(s + vec3{0, .68f, 0});
  chest = c.at(s + vec3{.02f, .40f, 0});
}
// Whether the body of the car lets the ray through to `hit`: above the sill and under the roof, and not through the load space of a van or a truck.
static bool throughGlass(const Vehicle &c, vec3 o, vec3 d, vec3 hit) {
  if (c.s().cls != VC_CAR || Player::openCab(c)) return true;
  const VehSpec &s = c.s();
  const float sill = s.seat.y + .34f;
  if (c.local(hit).y < sill) return false;
  const float u = carRay(c, o, d, len(hit - o));
  if (u >= len(hit - o) - .01f) return true;  // the shooter is inside the outline already
  const vec3 e = c.local(o + d * u);
  if (e.y < sill || e.y > s.cy + s.half.y - .04f) return false;
  return !((c.kind == VK_VAN || c.kind == VK_TRUCK) && e.x < s.seat.x - .6f);
}
Hit ray(vec3 o, vec3 d, float best, bool piercing) {
  Hit h;
  h.t = best;
  for (auto &c : cars.v) {
    if (!c.on) continue;
    const vec3 e = c.p + vec3{0, 1, 0} - o;
    const float along = dot(e, d), R = c.s().half.x + 1.5f;
    if (along < -R || along > h.t + R || dot(e, e) - along * along > R * R || !exposed(c)) continue;
    const VehS vs = view(c);
    const uint16_t in = seats(vs) & ~c.dead;
    for (int seat = 0; seat < 16; seat++) {
      if (!(in >> seat & 1)) continue;
      vec3 head, chest;
      body(c, vs, seat, head, chest);
      for (int part = 0; part < 2; part++) {
        const vec3 q = (part ? chest : head) - o;
        const float r = part ? .25f : .15f, b = dot(q, d), k = b * b - dot(q, q) + r * r;
        if (k < 0 || b < 0) continue;
        const float t = std::max(0.f, b - sqrtf(k));
        if (t >= h.t) continue;
        const bool glass = throughGlass(c, o, d, o + d * t);
        if ((!glass && !piercing) || carsRay(o, d, t, nullptr, c.id) < t) continue;
        h = {c.id, seat, part == 0, t, !glass};
      }
    }
  }
  return h;
}
bool aimPoint(int car, vec3 from, vec3 &at) {
  if (car < 0 || !exposed(cars.v[car])) return false;
  const Vehicle &c = cars.v[car];
  const VehS vs = view(c);
  const uint16_t in = seats(vs) & ~c.dead;
  float best = 1e9f;
  for (int seat = 0; seat < 16; seat++) {
    if (!(in >> seat & 1)) continue;
    vec3 head, chest;
    body(c, vs, seat, head, chest);
    const vec3 p = lerp(chest, head, .55f);  // high enough to clear the sill
    const float dist = len(p - from) + (seat ? .3f : 0);
    if (dist < best) best = dist, at = p;
  }
  return best < 1e9f;
}

// Somebody leaves the vehicle dead: onto the road as a limp body.
static void putOut(Vehicle &c, int seat, vec3 kick) {
  const Look l = lookOf(c);
  const VehS o = view(c);
  const Skel k = c.s().cls != VC_CAR ? riderSkel(o, l, 0) : seat ? passengerSkel(o, l, seat) : driverSkel(o);
  vec3 q = c.at({c.s().door.x, 0, (seat ? -1.f : 1.f) * (c.s().cls == VC_CAR ? c.s().door.z : .5f)});
  q.y = W.ground(q.x, q.z, c.p.y + .8f).y;
  const float yaw = c.yaw() + (seat ? -PI / 2 : PI / 2);
  const int i = life.eject(q, yaw, l, &k, c.v + kick, c.id);
  if (i < 0) return;
  life.npc[i].hp = 0;  // and does not get up
  life.npc[i].car = -1;
  life.npc[i].say = nullptr;
  life.npc[i].sayT = 0;
}
void empty(int car) {
  if (car < 0 || !cars.v[car].on) return;
  Vehicle &c = cars.v[car];
  for (int seat = 0; seat < 2; seat++)
    if (c.dead >> seat & 1) {
      if (c.s().cls == VC_CAR) putOut(c, seat, c.right() * (seat ? -1.6f : 1.6f));
      c.dead &= ~(1u << seat);
      c.wound[seat] = 0;
      if (seat) c.mate = 0;
    }
}
void shot(const Hit &h, vec3 o, vec3 d, float dmg) {
  Vehicle &c = cars.v[h.car];
  const vec3 at = o + d * h.t;
  if (h.metal) {
    const vec3 in = o + d * carRay(c, o, d, h.t);
    fx.sparks(in, d * -3.f, 9);
    noiseAt(SX_RICO, in, .5f, .8f);
  } else if (c.s().cls == VC_CAR) {  // the window it came in by
    const vec3 e = c.local(o + d * carRay(c, o, d, h.t));
    const int g = fabsf(e.z) > c.s().half.z * .7f ? (e.z > 0 ? VP_GLASS_RT : VP_GLASS_L) : e.x > c.s().seat.x ? VP_GLASS_F : VP_GLASS_R;
    cars.breakPane(c.id, g, d * 2.f);
  }
  fx.burst(at, d * -.8f, 5, .5f, {.22f, .02f, .02f}, .35f, .035f, Fx::VAPOUR, .6f, .4f);
  noiseAt(SX_PUNCH, at, .5f, .8f);
  const int squad = squadOf(c);
  const int kind = squad >= 0 ? (police.u[squad].law ? DR_COP : DR_GANG) : c.driver;
  const bool cop = kind == DR_COP, gang = kind == DR_GANG;
  const int w = c.wound[h.seat] + (int)(dmg * (h.head ? 400 : 160));
  c.wound[h.seat] = (uint8_t)std::min(w, 100);
  c.blame = DR_PLAYER;
  const bool killed = w >= 100;
  if (!gang) police.crime(killed ? (cop ? 1.2f : .8f) : (cop ? .7f : .4f), cop ? 3 : 2, c.p, cop);
  if (cop) police.fought = 7;
  if (!killed) {
    if (h.seat == 0) traffic.shot(c.id, o, false);
    return;
  }
  if (h.seat < 2 && squad >= 0) police.u[squad].crew = std::max(0, police.u[squad].crew - 1);
  if (c.s().cls != VC_CAR) {  // off the saddle; the machine goes on by itself and falls
    putOut(c, 0, d * 3.f + vec3{0, .8f, 0});
    c.driver = DR_NONE;
    c.in = VehCtl();
    if (c.mode == VM_RAIL) c.mode = VM_SIM;
    c.lane = -1;
    traffic.shot(c.id, o, true);
    return;
  }
  if (h.seat == 0) c.deadKind = (int8_t)c.driver;
  c.dead |= 1u << h.seat;
  if (h.seat) return;
  c.driver = DR_NONE;
  c.in = VehCtl();
  if (c.mode == VM_RAIL) c.mode = VM_SIM;
  c.lane = -1;
  if (fx.r.chance(.45f)) c.stuck = fx.r.r(3, 8);  // down on the horn
  traffic.shot(c.id, o, true);
}
}  // namespace Occupants
