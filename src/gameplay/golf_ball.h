// The golf ball and the clubs, for the player (ext/ft_golf.inl) and for everybody else on the course (life/golfers.inl). How it flies: golf_game.cpp.
#pragma once
// A golf ball in flight or rolling. It depends on the land, the trees and the wind alone: the same stroke gives the same shot.
struct GolfBall {
  enum End { MOVING, REST, CUP, WET, LOST };
  enum Heard { H_BOUNCE = 1, H_SAND = 2, H_LEAVES = 4, H_TRUNK = 8, H_SPLASH = 16, H_LIP = 32, H_SOLID = 64, H_PIN = 128 };
  vec3 p, v, wind, dry;  // dry: where it last was above playable ground
  float lift = 0, curve = 0, stop = 0, t = 0, still = 0;  // spin: what holds it up, what bends it to the right, how it bites when it lands
  bool fly = false, flat = false;                         // flat: on an endless level fairway, to measure the clubs
  bool dream = false;                                     // tried out in somebody's head: walls do not count
  int hole = -1;                                          // whose cup it can fall into, or -1
  vec2 cup;
  int heard = 0;  // since the last look
  float hard = 0;  // how hard the last knock was, m/s
  End step(float dt);

 private:
  void land(float y, vec3 n, Golf::Lie lie);
  bool trees(vec3 from);
  bool solids(vec3 from);
};
struct GolfClubDef {
  const char *name;
  ClubKind kind;
  float reach, loft, lift, stop, wild;  // metres with a full swing, carry and roll; degrees; spin; how much a bad hit spoils it
};
static constexpr int GOLF_CLUBS = 8, GOLF_PUTTER = 7;
extern const GolfClubDef GOLF_CLUB[GOLF_CLUBS];
