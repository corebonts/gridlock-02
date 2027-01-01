// ---- people in and on vehicles -----------------------------------------------
// Everything here works from the snapshot alone, so the player, traffic and replays all sit the same way.



Skel carSkel(const VehS &o, const Look &L, float effort, int seat);
Skel passengerSkel(const VehS &o, const Look &L, int seat);

// ---- helmets, and the riders of traffic --------------------------------------
struct HelmetArt {
  GpuMesh shell[2];
  void init();
};
SHARED HelmetArt helmetArt;
static void drawHelmet(const Skel &s, vec3 col, bool far) {
  vec3 up = norm(s.j[J_HEAD] - s.j[J_NECK]), f = norm(s.j[J_LOOK] - s.j[J_HEAD]);
  R.inst(&helmetArt.shell[far], mTrans(s.j[J_HEAD] + up * .010f) * mQuat(qbasis(norm(projPlane(f, up) + up * .02f), up)), {col.x, col.y, col.z, 1});
}
// Joints of whoever drives or rides o; passengerSkel for anyone else on board.
Skel riderSkel(const VehS &o, const Look &L, float effort);
Look driverLook(const VehS &o);
void drawRiders(MB &b, const Snap &s, const View &v);
void drawHeli(vec3 p, quat q, vec4 tint, float turn, float spin, float D, bool burnt, bool law);
// ---- drawing vehicles from a snapshot ----------------------------------------
// Intact cars are one body mesh, one glass mesh and four wheels. Once something is loose or gone the car is drawn part by part.


static const std::vector<VehS> &farTraffic(const Snap &s,
                                           const View &v);  // vehicles that are not in the pool: distant traffic and parked cars, from the traffic module

