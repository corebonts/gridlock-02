// Where the skaters ride: closed lines through the parks, and the places at the side where they rest and watch. All of it in metres from the park's own
// middle; heights come from W.ground. yaw as yawDir(): 0 = east (+x), PI/2 = south (+z).
struct SkatePt {
  float x, z;
  int cue;
};  // cue 1: flat and straight for the next three metres and a half, a place for a trick. 2: on top of a box or a pyramid, room for an ollie down the far bank
struct SkateRest {
  float x, z, yaw;
  bool sit;
};
struct SkateLine {
  float v;
  const SkatePt *p;
  int n;
};  // v: the speed he keeps up by pushing
struct SkatePark {
  float x, y, z;
  const SkateLine *line;
  int lines;
  const SkateRest *rest;
  int rests;
};  // y: a little above the ground
// The skate block, the park between its two quarter pipes: along the south lane and back over the funbox; the north lane there and back, round the two who
// always stand there; and flat ground by the fence.
static const SkatePt BLOCK_BOX[] = {{9, 29.2f, 0}, {13, 29.3f, 1}, {20, 29.3f, 0}, {27, 29.3f, 1}, {33, 29.3f, 0}, {39, 28.9f, 0}, {41.4f, 27.4f, 0}, {39, 25.9f, 0}, {34, 25.2f, 0}, {29, 25.15f, 0}, {21.2f, 25.15f, 2}, {15, 25.2f, 0}, {10.5f, 25.6f, 0}, {6.6f, 26.2f, 0}, {4.5f, 27.7f, 0}, {6.4f, 29, 0}},
                         BLOCK_NORTH[] = {{14, 21.2f, 0}, {17.5f, 21, 1}, {23, 21, 0}, {27, 21.3f, 0}, {31, 22.6f, 0}, {35.5f, 22.6f, 0}, {39.2f, 22, 0}, {41.4f, 20.6f, 0}, {39.2f, 19.25f, 0}, {35, 19.1f, 0}, {30, 19.2f, 0}, {24.5f, 19.9f, 1}, {18, 20.5f, 0}, {13, 20.95f, 0}, {9.4f, 21.2f, 0}, {6.5f, 21.4f, 0}, {4.5f, 22.6f, 0}, {6.5f, 23.7f, 0}, {10, 22.7f, 0}},
                         BLOCK_FLAT[] = {{30, 32.3f, 1}, {35, 32.3f, 0}, {37.2f, 34.5f, 0}, {35, 36.7f, 1}, {30, 36.7f, 0}, {27.8f, 34.5f, 0}};
static const SkateLine BLOCK_LINES[] = {{5.3f, BLOCK_BOX, 16}, {4.9f, BLOCK_NORTH, 19}, {3.2f, BLOCK_FLAT, 6}};
static const SkateRest BLOCK_REST[] = {{18.2f, 36.9f, -1.5f, false}, {20.4f, 37.1f, -1.7f, false}, {23.0f, 36.8f, -1.2f, false}, {23.4f, 13.2f, 1.6f, false}, {25.6f, 13.5f, 1.8f, false}, {15.8f, 36.7f, -1.4f, false}};
// Battery Banks: over the pyramid and home along the south side; between spine and pyramid, pipe to pipe; flat ground before the wallride.
static const SkatePt BANKS_OVER[] = {{-10, 1.65f, 1}, {-4, 1.7f, 0}, {.2f, 1.7f, 2}, {8, 1.65f, 1}, {14, 1.6f, 0}, {16.6f, 1.6f, 0}, {18.8f, 2.7f, 0}, {16.6f, 3.8f, 0}, {13, 5.4f, 0}, {8.5f, 8.2f, 0}, {4, 8.7f, 1}, {-3, 8.7f, 0}, {-8.5f, 8.2f, 0}, {-13, 5.5f, 0}, {-16.6f, 3.9f, 0}, {-18.8f, 2.7f, 0}, {-16.6f, 1.6f, 0}},
                         BANKS_PIPES[] = {{-12.5f, -4.6f, 1}, {-6, -4.65f, 0}, {0, -4.65f, 0}, {8, -4.65f, 1}, {13, -4.6f, 0}, {16.6f, -4.5f, 0}, {18.8f, -3.4f, 0}, {16.6f, -2.3f, 0}, {12, -3.3f, 0}, {7, -4.5f, 0}, {0, -4.65f, 0}, {-7, -4.45f, 0}, {-12, -3.3f, 0}, {-16.6f, -2.3f, 0}, {-18.8f, -3.4f, 0}, {-16.6f, -4.5f, 0}},
                         BANKS_FLAT[] = {{-12.2f, -7.7f, 1}, {-7.3f, -7.7f, 0}, {-5.1f, -9.9f, 0}, {-7.3f, -12.1f, 1}, {-12.2f, -12.1f, 0}, {-14.4f, -9.9f, 0}};
static const SkateLine BANKS_LINES[] = {{5.4f, BANKS_OVER, 17}, {5.2f, BANKS_PIPES, 16}, {3.2f, BANKS_FLAT, 6}};
static const SkateRest BANKS_REST[] = {{6.4f, 10.42f, -PI / 2, true}, {-15.2f, 12.4f, -1.0f, false}, {9.4f, 10.42f, -PI / 2, true}, {15.6f, 11.2f, -2.1f, false}, {-3.2f, 12.4f, -1.4f, false}, {-19.6f, 10.6f, -.6f, false}};
// The park behind the fire house in Palisade Heights, the same course a little smaller.
static const SkatePt HOUSE_OVER[] = {{-9.5f, 1.45f, 1}, {-4, 1.5f, 0}, {.2f, 1.5f, 2}, {8, 1.5f, 1}, {12.5f, 1.45f, 0}, {15.1f, 1.45f, 0}, {17.2f, 2.5f, 0}, {15.1f, 3.6f, 0}, {12, 5.2f, 0}, {8, 7.9f, 0}, {4, 8.35f, 1}, {-3, 8.35f, 0}, {-8, 7.9f, 0}, {-12, 5.2f, 0}, {-15.1f, 3.6f, 0}, {-17.2f, 2.5f, 0}, {-15.1f, 1.45f, 0}},
                         HOUSE_PIPES[] = {{-11.5f, -4.9f, 1}, {-6, -4.95f, 0}, {0, -4.95f, 0}, {7.2f, -4.95f, 1}, {12, -4.9f, 0}, {15.1f, -4.8f, 0}, {17.2f, -3.7f, 0}, {15.1f, -2.6f, 0}, {11, -3.6f, 0}, {6.5f, -4.8f, 0}, {0, -4.95f, 0}, {-6.5f, -4.8f, 0}, {-11, -3.6f, 0}, {-15.1f, -2.6f, 0}, {-17.2f, -3.7f, 0}, {-15.1f, -4.8f, 0}},
                         HOUSE_FLAT[] = {{-11, -7.7f, 1}, {-7, -7.7f, 0}, {-4.9f, -9.8f, 0}, {-7, -11.9f, 1}, {-11, -11.9f, 0}, {-13.1f, -9.8f, 0}};
static const SkateLine HOUSE_LINES[] = {{5.3f, HOUSE_OVER, 17}, {5.1f, HOUSE_PIPES, 16}, {3.1f, HOUSE_FLAT, 6}};
static const SkateRest HOUSE_REST[] = {{-15.4f, 11.6f, -.9f, false}, {4.6f, 12.4f, -1.7f, false}, {-3.2f, 12.2f, -1.4f, false}, {14.6f, 11.6f, -2.2f, false}, {2.6f, 11.9f, -1.6f, false}, {17.2f, 10.2f, -2.5f, false}};
static const SkatePark PARKS[] = {{0, .5f, 0, BLOCK_LINES, 3, BLOCK_REST, 6}, {728, .5f, 1864, BANKS_LINES, 3, BANKS_REST, 6}, {-1588.1f, 40.6f, -354.5f, HOUSE_LINES, 3, HOUSE_REST, 6}};
static constexpr int PARK_N = sizeof PARKS / sizeof *PARKS;
