// Palisade Heights Golf Club (src/core/golf_course.inl has its land): the ground with crisp edges between the kinds of grass, water, trees, what stands at
// the tees and greens, the clubhouse, the cart barn and the driving range.
inline static vec4 tGolfTee[Golf::HOLES], tGolfFlag[Golf::HOLES], tGolfGate, tGolfShop, tGolfCarts, tGolfRange, tGolf150, tGolfSlow;
void paintGolf();
void golfGround(const Rect &t, bool fine);
void golfWater(const Rect &t, bool fine);
void golfTrees(const Rect &t, bool fine);
void golfWild(const Rect &t, bool fine);
void golfHoles(const Rect &t, bool fine);
void golfFlag(vec3 p, int k, bool fine);
void golfClub(bool fine);
void golfYard(const Rect &t, bool fine);
void golfRange(const Rect &t, bool fine);
static void golfCarts(std::vector<Spot> &out);
void golfCourse(const Rect &t, bool fine, std::vector<Rect> &ground);
