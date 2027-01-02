// Golfers, from the snapshot alone. NpcS::a how far the swing is (see golfBody), b its size, pet his ball, petYaw and petPh where the bag stands (x and z from
// his feet), phone how far he is over the ball, item the GI_ bits.
enum GolfItem { GI_CLUB = 3, GI_HAND = 4, GI_BALL = 8, GI_BAG = 16, GI_DOWN = 32, GI_MOWER = 64, GI_HUE = 128 };  // CLUB: a ClubKind. HAND: he has it in his
// hand. DOWN: the bag stands on the ground. MOWER: he sits on one. HUE: times 0..7, the colour of the bag
static constexpr float MOWER_SEAT = .66f;
static BodyIn golferBody(const NpcS &n, const Look &L, vec3 &shaft) { return golfBody(n.p, n.yaw, (ClubKind)std::min(n.item & GI_CLUB, 2), n.a, n.b, L, shaft); }
static void golferPose(const NpcS &n, const Look &L, Skel &k, vec3 &lk, float w) {
  if (n.item & GI_MOWER) {  // both hands on the wheel
    const vec3 F = yawDir(n.yaw), R_{-F.z, 0, F.x}, c = n.p + F * .40f + vec3{0, .34f, 0};
    for (int q : {0, 1}) {
      const int a = q ? J_SHR : J_SHL, pm = q ? J_PMR : J_PML;
      const vec3 o = R_ * (q ? 1.f : -1.f);
      vec3 h = c + o * .13f;
      k.j[a + 1] = ik2(k.j[a], h, UARM * L.scale, FARM * L.scale, o * .5f - vec3{0, 1, 0});
      k.j[a + 2] = h;
      k.j[pm] = h + F * .05f - o * .03f;
    }
    lk = norm(F - vec3{0, .22f, 0});
    return;
  }
  vec3 shaft;
  const Skel g = planted(n, L, golferBody(n, L, shaft), 0);
  k = blendSkel(k, g, w);
  lk = norm(k.j[J_LOOK] - k.j[J_HEAD]);
}
