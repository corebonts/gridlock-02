// ============================================================================
//  PEOPLE IN VEHICLES
//     Who sits where, and what a bullet of the player's does to them: it goes
//     through the window (the pane bursts) or straight through the open air.
//     The code is in occupants.cpp.
// ============================================================================
// Seats, as bits of seats() and of Vehicle::dead: 0 the wheel (or the saddle), 1 beside the driver, 2 a cab's fare; on a bus 2..15 are its riders.
namespace Occupants {
uint16_t seats(const VehS &o);  // who is on board, shot or not: the one list for drawing and for bullets
vec3 fareSeat(const VehS &o);   // where the stand-ins sit, body frame
vec3 busSeat(int q);
struct Hit {
  int car = -1, seat = 0;
  bool head = false;
  float t = 0;  // along the ray
  bool metal = false;  // it came through the bodywork, not a window
};
Hit ray(vec3 o, vec3 d, float best, bool piercing = false);  // piercing: doors and roofs do not stop it
                                                                   // the first living person in a vehicle that a bullet would reach before `best`
bool aimPoint(int car, vec3 from, vec3 &at);          // where to aim at the nearest of them; false when there is nobody
void shot(const Hit &h, vec3 o, vec3 d, float dmg);   // the bullet has arrived
void step(Vehicle &c, float dt);                      // collapse, door swing, wheel horn, and tumbling out
void empty(int car);                                  // the front seats are wanted: whoever was shot there is put out on the road
}  // namespace Occupants
