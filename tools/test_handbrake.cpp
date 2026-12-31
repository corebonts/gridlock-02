// Run with ./tools/run_game_test.sh tools/test_handbrake.cpp --dev
#include "src/gridlock.cpp"
#include <cassert>

// Start at 20 m/s on flat asphalt. Pull for half a second, steer the exit
// for half a second, then centre the wheel and let the car settle.
static float handbrakeTurn(float entry, float exitSteer) {
  int id = cars.spawn(VK_CAB, {avX(A6), 0, stZ(47)}, 0, VM_SIM);
  assert(id >= 0);
  Vehicle &c = cars.v[id];
  c.driver = DR_PLAYER;
  c.v = {20, 0, 0};
  for (float &w : c.wv) w = c.speed() / c.s().wheelR;

  float peak = 0;
  for (int tick = -30; tick < 420; ++tick) {
    gTime = (tick + 30) * DT;
    c.in.hand = tick >= 0 && tick < 60;
    c.in.steer = tick < 0 ? 0 : tick < 60 ? entry : tick < 120 ? exitSteer : 0;
    cars.step(DT);
    if (tick >= 60) peak = std::max(peak, fabsf(c.yaw()));
  }
  float degrees = c.yaw() * 180 / PI;
  if (exitSteer == 0) assert(peak * 180 / PI - fabsf(degrees) < 5);
  assert(!c.handSlide && fabsf(dot(c.v, c.right())) < .5f && fabsf(c.w.y) < .1f);
  cars.remove(id);
  return degrees;
}

int main() {
  // Leave the collision cells empty to isolate tyre forces from kerbs and traffic.
  W.cell.resize(W.GX * W.GZ);
  W.rcell.resize(W.GX * W.GZ);
  for (float wet : {0.f, 1.f}) {
    gEnv.wet = wet;
    assert(fabsf(handbrakeTurn(0, 0)) < 1);
    for (float dir : {-1.f, 1.f}) {
      float counter = dir * handbrakeTurn(dir, -dir);
      float neutral = dir * handbrakeTurn(dir, 0);
      float held = dir * handbrakeTurn(dir, dir);
      printf("wet=%.0f steer=%+.0f: counter %.1f, neutral %.1f, held %.1f degrees\n", wet, dir, counter, neutral, held);
      assert(neutral > 30 && neutral < 80);
      assert(counter + 5 < neutral && neutral + 5 < held);
    }
  }
  return 0;
}
